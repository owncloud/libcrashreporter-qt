# Writes Breakpad's macOS exception_handler.cc with libcrashreporter-qt's changes:
#   cmake -DIN=<submodule exception_handler.cc> -DOUT=<patched copy> -P patch_exception_handler.cmake
#
# The handler thread reads the ExceptionHandler (handler_port_) at the top of each loop. It was
# detached, and Teardown() did not wait for it, so ~ExceptionHandler() could free the object before
# the thread had read it: a heap-use-after-free for a handler deleted soon after it was created.
# Now the thread is joinable, and Teardown() delivers the shutdown message (blocking) and joins the
# thread before the object can be freed. Upstream Breakpad has the same code as of 5dea89f6 (2026-11). Fails if a patched part is
# not found: check this when bumping the submodule.

file(READ "${IN}" content)

function(replace from to)
    string(FIND "${content}" "${from}" pos)
    if(pos EQUAL -1)
        message(FATAL_ERROR "${IN}: not found, update ${CMAKE_CURRENT_LIST_FILE}:\n${from}")
    endif()
    string(REPLACE "${from}" "${to}" content "${content}")
    set(content "${content}" PARENT_SCOPE)
endfunction()

replace([==[PTHREAD_CREATE_DETACHED]==] [==[PTHREAD_CREATE_JOINABLE]==])

# POSIX leaves the pthread_t unspecified when pthread_create() fails.
replace([==[    result = thread_create_result ? KERN_FAILURE : KERN_SUCCESS;
]==] [==[    if (thread_create_result)
      handler_thread_ = NULL;
    result = thread_create_result ? KERN_FAILURE : KERN_SUCCESS;
]==])

replace([==[bool ExceptionHandler::Teardown() {
  kern_return_t result = KERN_SUCCESS;
  is_in_teardown_ = true;

  if (!UninstallHandler(false))
    return false;

  // Send an empty message so that the handler_thread exits
  if (SendMessageToHandlerThread(kShutdownMessage)) {
    mach_port_t current_task = mach_task_self();
    result = mach_port_deallocate(current_task, handler_port_);
    if (result != KERN_SUCCESS)
      return false;
  } else {
    return false;
  }

  handler_thread_ = NULL;
  handler_port_ = MACH_PORT_NULL;
  pthread_mutex_destroy(&minidump_write_mutex_);

  return result == KERN_SUCCESS;
}
]==] [==[bool ExceptionHandler::Teardown() {
  kern_return_t result = KERN_SUCCESS;
  is_in_teardown_ = true;

  // As upstream: if the exception ports could not be restored, they may still point at
  // handler_port_, so the handler thread keeps serving it.
  if (!UninstallHandler(false))
    return false;

  // libcrashreporter-qt: the handler thread reads this object until it receives the shutdown
  // message, so the message is sent blocking (upstream gives up on a full queue) and the thread
  // is joined before the object can be freed. On the handler thread itself (deleting the handler
  // from its own callback, which is not supported) the send does not block and there is no join.
  const bool on_handler_thread =
      handler_thread_ && pthread_equal(handler_thread_, pthread_self());
  ExceptionMessage msg;
  memset(&msg, 0, sizeof(msg));
  msg.header.msgh_id = kShutdownMessage;
  msg.header.msgh_size = sizeof(msg) - sizeof(msg.padding);
  msg.header.msgh_remote_port = handler_port_;
  msg.header.msgh_bits = MACH_MSGH_BITS(MACH_MSG_TYPE_COPY_SEND,
                                        MACH_MSG_TYPE_MAKE_SEND_ONCE);
  result = mach_msg(&(msg.header),
                    on_handler_thread ? (MACH_SEND_MSG | MACH_SEND_TIMEOUT) : MACH_SEND_MSG,
                    msg.header.msgh_size, 0, 0, MACH_MSG_TIMEOUT_NONE, MACH_PORT_NULL);
  if (result != KERN_SUCCESS)
    return false;

  if (handler_thread_ && !on_handler_thread)
    pthread_join(handler_thread_, NULL);
  handler_thread_ = NULL;

  // The send right, and once the thread is gone also the receive right (upstream leaks it).
  mach_port_t current_task = mach_task_self();
  result = mach_port_deallocate(current_task, handler_port_);
  if (result == KERN_SUCCESS && !on_handler_thread)
    result = mach_port_mod_refs(current_task, handler_port_, MACH_PORT_RIGHT_RECEIVE, -1);
  handler_port_ = MACH_PORT_NULL;
  pthread_mutex_destroy(&minidump_write_mutex_);

  return result == KERN_SUCCESS;
}
]==])

file(WRITE "${OUT}" "${content}")
