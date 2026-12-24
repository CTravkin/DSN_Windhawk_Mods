#include "../Mod/explorer-item-pins.wh.cpp"

#include <cstdio>
#include <cstdlib>
#include <thread>

namespace {
using namespace explorer_item_pins;

void Require(bool success, const char* message) {
    if (success) return;
    std::fprintf(stderr, "FAIL %s\n", message);
    std::_Exit(1);
}

void Pump() {
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
    Sleep(1);
}

enum class Scenario { Normal, Busy, Intercept, Detached, Dialog, Menu };
Scenario scenario;
unsigned intercepted, retries;

LRESULT CALLBACK Filter(HWND window, UINT message, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    const auto operation = scenario == Scenario::Menu ? CommandUiOperation::CancelClassicMenu
                                                      : CommandUiOperation::Remove;
    if (IsStopRequest(message, wp, lp, operation)) {
        if (message == CommandUiMessage() && scenario != Scenario::Normal && scenario != Scenario::Busy) {
            ++intercepted;
            return TRUE;  // A later subclass claims success without forwarding the request.
        }
        if (message == WM_NULL) ++retries;
        if (scenario == Scenario::Detached) return TRUE;
        if (scenario == Scenario::Dialog) return FileDialogProcHook<0>(window, message, wp, lp);
        if (scenario == Scenario::Menu)
            return ClassicMenuOwnerSubclass(window, message, wp, lp, reinterpret_cast<UINT_PTR>(currentClassicMenu), 0);
    }
    return DefSubclassProc(window, message, wp, lp);
}

void VerifyWindow(Scenario test) {
    scenario = test;
    intercepted = retries = 0;
    stopping = false;
    explorerProcess = true;
    commandUiActive = true;
    dialogTrackers.emplace();
    const auto window = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    Require(window && CommandUiMessage(), "create message-only window");
    std::shared_ptr<WindowCommands> state;
    std::shared_ptr<DialogScope> dialog;
    if (test == Scenario::Dialog) {
        dialog = std::make_shared<DialogScope>(DialogKind::Open, window, nullptr, PinStore(L"unused"));
        dialogTrackers->emplace(window, dialog);
        dialog->Link();
    } else if (test != Scenario::Menu) {
        state = TrackCommandWindow(window);
        Require(state && CommandsForWindow(window) == state, "track command window");
    }
    if (test == Scenario::Detached)
        Require(RemoveWindowSubclass(window, CommandWindowSubclass, commandSubclassId), "remove host subclass early");
    Require(SetWindowSubclass(window, Filter, 42, 0), "install test filter");

    std::atomic_bool done{};
    const auto unload = [&] {
        Wh_ModBeforeUninit();
        Wh_ModUninit();
        done = true;
    };
    std::thread worker;
    if (test == Scenario::Menu) {
        classicMenuEnabled = classicMenuHooksReady = true;
        originalDoClassicMenu = [](void* context, IContextMenu*, HMENU, const POINT&, IShellItemArray*) {
            auto& start = *static_cast<std::pair<HWND, std::thread*>*>(context);
            currentClassicMenu->owner = start.first;
            currentClassicMenu->cancelOnOwnerThread = true;
            *start.second = std::thread([] { StopClassicMenus(); });
            while (!retries) Pump();
        };
        stopping = true;
        std::pair<HWND, std::thread*> context{window, &worker};
        DoClassicMenuHook(&context, nullptr, nullptr, POINT{}, nullptr);
        worker.join();
        Require(!classicMenuCalls, "menu call drained");
        unload();
    } else {
        worker = std::thread(unload);
        while (!stopping) Sleep(1);
        if (test == Scenario::Busy) {
            Sleep(750);
            Require(!done && CommandsForWindow(window) == state, "timeout must not release a busy window");
        }
        while (!done) Pump();
        worker.join();
    }
    if (test != Scenario::Normal && test != Scenario::Busy)
        Require(intercepted && retries, "retry a swallowed message via an independent route");
    if (state) Require(state->closing && !CommandsForWindow(window) && commandWindows.empty(), "detach commands");
    if (dialog) Require(dialog->stopped && !currentDialog && !dialogCallbacks, "unlink dialog on owner thread");
    Require(RemoveWindowSubclass(window, Filter, 42) && DestroyWindow(window), "destroy hidden window");
}

LRESULT CALLBACK ModalLoop(HWND window, UINT message, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (message != WM_APP + 1) return DefSubclassProc(window, message, wp, lp);
    std::atomic_bool& done = *reinterpret_cast<std::atomic_bool*>(lp);
    std::thread worker([&] {
        Wh_ModBeforeUninit();
        Wh_ModUninit();
        done = true;
    });
    while (CommandsForWindow(window)) Pump();
    Sleep(150);
    Require(!done, "outer subclass frame must survive nested removal");
    *reinterpret_cast<std::thread*>(wp) = std::move(worker);
    return TRUE;
}

void VerifyNestedRemoval() {
    stopping = false;
    commandUiActive = true;
    dialogTrackers.emplace();
    const auto window = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    Require(window && SetWindowSubclass(window, ModalLoop, 1, 0) && TrackCommandWindow(window),
            "install a lower handler that pumps messages");
    std::atomic_bool done{};
    std::thread worker;
    Require(SendMessageW(window, WM_APP + 1, reinterpret_cast<WPARAM>(&worker), reinterpret_cast<LPARAM>(&done)),
            "run nested removal");
    worker.join();
    Require(done && !commandCallbacks && !CommandsForWindow(window), "drain outer callback");
    Require(RemoveWindowSubclass(window, ModalLoop, 1) && DestroyWindow(window), "destroy nested test window");
}

LRESULT CALLBACK SkipDestroy(HWND window, UINT message, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (message == WM_NCDESTROY) return 0;
    return DefSubclassProc(window, message, wp, lp);
}

void VerifyLostOwner() {
    stopping = false;
    commandUiActive = true;
    dialogTrackers.emplace();
    const auto lost = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    const auto live = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    auto state = TrackCommandWindow(live);
    Require(lost && state, "create lost dialog and live Explorer owner");
    auto scope = std::make_shared<DialogScope>(DialogKind::Open, lost, nullptr, PinStore(L"unused"));
    dialogTrackers->emplace(lost, scope);
    scope->Link();
    // A different thread can receive the same numeric HWND after a missed destruction.
    std::thread other([&] {
        UntrackDialog(lost);
        Require(!UpdateTrackedDialog(lost, scope->timer), "ignore a timer from another thread");
    });
    other.join();
    Require(!scope->stopped && dialogTrackers->contains(lost), "preserve the original dialog on foreign cleanup");
    std::puts("PASS wrong-thread dialog messages");
    Require(DestroyWindow(lost) && !IsWindow(lost), "simulate missing dialog WM_NCDESTROY");
    const auto otherWindow = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    auto orphan = TrackCommandWindow(otherWindow);
    Require(orphan && SetWindowSubclass(otherWindow, SkipDestroy, 42, 0), "intercept command window destruction");
    const DWORD ownerThread = GetCurrentThreadId();
    bool releasedOnOwner = false;
    orphan->write = std::shared_ptr<PinWrite>(new PinWrite{}, [&](PinWrite* item) {
        releasedOnOwner = GetCurrentThreadId() == ownerThread;
        delete item;
    });
    Require(DestroyWindow(otherWindow) && !orphan->closing, "skip command WM_NCDESTROY");
    std::atomic_bool done{};
    std::thread worker([&] {
        Wh_ModBeforeUninit();
        Wh_ModUninit();
        done = true;
    });
    while (!done) Pump();
    worker.join();
    Require(!dialogTrackers && !currentDialog && scope->stopped && !activeDialogs, "unlink orphaned dialog");
    Require(orphan->closing && releasedOnOwner && commandWindows.empty(), "release lost window on its own thread");
    Require(state->closing && !CommandsForWindow(live), "clean live owner");
    Require(DestroyWindow(live), "destroy remaining test window");
}

void VerifyRefresh(const fs::path& folder) {
    stopping = false;
    const PinStore store(folder / L"refresh.json");
    const ExplorerSelection file{folder, folder / L"sample.txt"};
    const ExplorerSelection other{folder, folder / L"unrelated.txt"};
    AttachedPinCommand button(nullptr, false), menu(nullptr, true);
    for (auto* command : {&button, &menu}) {
        command->selection = file;
        command->action = PinAction::Pin;
        command->UpdateSelection(file, false, true);
        Require(command->action == PinAction::Pin && command->needsLookup, "keep action while awaiting refresh");
    }
    Require(indicatorPins.Apply(store, file, PinAction::Pin), "pin from the other window");
    for (auto* command : {&button, &menu}) {
        command->UpdateSelection(file, false, true);
        Require(command->action == PinAction::Unpin, "offer the new action during refresh");
    }
    Require(indicatorPins.Apply(store, file, *button.action), "first click reverses the other window's pin");
    menu.UpdateSelection(file, false, true);
    Require(menu.action == PinAction::Pin, "offer Pin after unpin");
    menu.UpdateSelection(other, false, true);
    Require(!menu.action, "never reuse an action for a different selection");
}

void VerifyWork(const fs::path& folder) {
    stopping = false;
    dialogTrackers.emplace();
    const PinStore store(folder / L"pins.json");
    const ExplorerSelection selection{folder, folder / L"sample.txt"};
    IndicatorPins pins;
    Require(moduleWork.Start(), "start worker pool");
    std::atomic_bool ready{}, release{}, cancelled{}, written{}, done{};
    Require(QueueModuleWork([&] {
        ready = true;
        while (!release) Sleep(1);
        std::vector<Item> entries;
        try { ReadDirectoryIdentities(folder, {}, entries); } catch (const ScanCancelled&) { cancelled = true; }
        written = pins.Apply(store, selection, PinAction::Pin);
    }), "queue folder read and accepted write");
    while (!ready) Sleep(1);
    std::thread worker([&] {
        Wh_ModBeforeUninit();
        Wh_ModUninit();
        done = true;
    });
    while (!stopping) Sleep(1);
    Sleep(100);
    Require(!done, "keep worker alive until blocked work returns");
    release = true;
    worker.join();
    const auto records = store.ReadFolder(folder);
    Require(cancelled && written && records.size() == 1 && records[0].name == L"sample.txt",
            "cancel speculative scan without losing the accepted pin");
    Require(!QueueModuleWork([] {}), "reject work after unload");
}
}  // namespace

int wmain(int argc, wchar_t** argv) {
    Require(argc == 2 && SUCCEEDED(RoInitialize(RO_INIT_SINGLETHREADED)), "initialize test apartment");
    std::thread([] { Sleep(20000); Require(false, "unload watchdog expired"); }).detach();
    for (auto scenario : {Scenario::Normal, Scenario::Busy, Scenario::Intercept,
                          Scenario::Detached, Scenario::Dialog, Scenario::Menu}) {
        VerifyWindow(scenario);
        std::printf("PASS %s\n", std::array{"normal", "busy", "intercepted", "detached", "dialog", "menu"}[int(scenario)]);
    }
    VerifyNestedRemoval();
    std::puts("PASS nested removal");
    VerifyRefresh(argv[1]);
    std::puts("PASS toolbar and context menu during refresh");
    VerifyWork(argv[1]);
    std::puts("PASS cancellation and write drain");
    VerifyLostOwner();
    std::puts("PASS lost owner and remaining live window");
    RoUninitialize();
    return 0;
}
