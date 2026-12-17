void sceKernelTerminateDeleteThread(Implementation& implementation, psprecomp::State& state) {
#if !defined(__PSP__)
  std::lock_guard lock(implementation.objects_mutex);
  auto it = implementation.threads.find(static_cast<int>(state.gpr[4]));
  if (it == implementation.threads.end()) {
    state.gpr[2] = 0x80020198U;
    return;
  }
  auto thread = it->second;
  // Reap completed workers only. A live thread still owns its stack.
  if (thread->finished && thread->uid != current_thread_id) {
    if (thread->host_thread.joinable()) thread->host_thread.join();
    implementation.free_heap(thread->tls_address, 0x100U);
    const auto bytes = align_up(thread->stack_size, 64U);
    if (thread->stack_address == implementation.memory_base + implementation.stack_cursor)
      implementation.stack_cursor += bytes;
    else
      implementation.free_heap(thread->stack_address, bytes);
    implementation.threads.erase(it);
  }
  state.gpr[2] = 0U;
#else
  (void)implementation;
  state.gpr[2] = unimplemented;
#endif
}
