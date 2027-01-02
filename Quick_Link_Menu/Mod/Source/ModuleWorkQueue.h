class ModuleWorkQueue {
public:
    bool Start() {
        const std::lock_guard guard(lock_);
        group_ = CreateThreadpoolCleanupGroup();
        if (!group_) return false;
        InitializeThreadpoolEnvironment(&environment_);
        SetThreadpoolCallbackCleanupGroup(&environment_, group_, nullptr);
        return true;
    }

    bool Submit(PTP_SIMPLE_CALLBACK callback, void* context = nullptr) {
        const std::lock_guard guard(lock_);
        return group_ && TrySubmitThreadpoolCallback(callback, context, &environment_);
    }

    DWORD StartThread(LPTHREAD_START_ROUTINE run, void* context) {
        const std::lock_guard guard(lock_);
        if (!group_) return ERROR_CANCELLED;
        std::erase_if(threads_, [](HANDLE thread) {
            if (WaitForSingleObject(thread, 0) != WAIT_OBJECT_0) return false;
            CloseHandle(thread);
            return true;
        });

        // Allocate the slot before starting the thread so Stop cannot miss it.
        auto& thread = threads_.emplace_back();
        thread = CreateThread(nullptr, 0, run, context, 0, nullptr);
        if (thread) return ERROR_SUCCESS;
        const auto error = GetLastError();
        threads_.pop_back();
        return error;
    }

    void Stop() {
        std::vector<HANDLE> threads;
        PTP_CLEANUP_GROUP group;
        {
            const std::lock_guard guard(lock_);
            group = std::exchange(group_, nullptr);
            threads.swap(threads_);
        }
        if (!group) return;
        // Run queued callbacks so they can release their own context.
        CloseThreadpoolCleanupGroupMembers(group, FALSE, nullptr);
        CloseThreadpoolCleanupGroup(group);
        DestroyThreadpoolEnvironment(&environment_);
        for (HANDLE thread : threads) {
            WaitForSingleObject(thread, INFINITE);
            CloseHandle(thread);
        }
    }

private:
    std::mutex lock_;
    std::vector<HANDLE> threads_;
    PTP_CLEANUP_GROUP group_{};
    TP_CALLBACK_ENVIRON environment_{};
};
