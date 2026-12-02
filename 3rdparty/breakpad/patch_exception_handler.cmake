# Writes Breakpad's macOS exception_handler.cc with libcrashreporter-qt's changes:
#   cmake -DIN=<submodule exception_handler.cc> -DOUT=<patched copy> -P patch_exception_handler.cmake
#
# The handler thread reads the ExceptionHandler (handler_port_) at the top of each loop. It was
# detached, and Teardown() did not wait for it, so ~ExceptionHandler() could free the object before
# the thread had read it: a heap-use-after-free for a handler deleted soon after it was created.
# Now the thread is joinable, and Teardown() stops and joins it before returning, also on its error
# paths. Upstream Breakpad has the same code as of 5dea89f6 (2026-11). Fails if a patched part is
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

# usleep() in Teardown()
replace([==[#include <signal.h>
]==] [==[#include <signal.h>
#include <unistd.h>
]==])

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

  // libcrashreporter-qt: the handler thread reads this object until it receives the shutdown
  // message, so it is stopped and joined before anything returns early, also when uninstalling
  // the handler fails. Not on the handler thread itself: deleting the handler from its own
  // callback is not supported.
  const bool uninstalled = UninstallHandler(false);

  // Send an empty message so that the handler_thread exits
  bool stopped = SendMessageToHandlerThread(kShutdownMessage);
  const bool other_thread = handler_thread_ && !pthread_equal(handler_thread_, pthread_self());
  // The send does not block: retry while the handler thread drains a full queue.
  for (int attempt = 0; !stopped && other_thread && attempt < 100; ++attempt) {
    usleep(10000);
    stopped = SendMessageToHandlerThread(kShutdownMessage);
  }
  if (other_thread) {
    if (stopped)
      pthread_join(handler_thread_, NULL);
    else
      pthread_detach(handler_thread_);
  }
  handler_thread_ = NULL;

  if (!uninstalled || !stopped)
    return false;

  mach_port_t current_task = mach_task_self();
  result = mach_port_deallocate(current_task, handler_port_);
  if (result != KERN_SUCCESS)
    return false;

  handler_port_ = MACH_PORT_NULL;
  pthread_mutex_destroy(&minidump_write_mutex_);

  return result == KERN_SUCCESS;
}
]==])

file(WRITE "${OUT}" "${content}")
