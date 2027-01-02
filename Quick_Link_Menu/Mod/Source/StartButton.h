namespace StartButton {
namespace Composition = winrt::Windows::UI::Composition;
using Brush = Composition::CompositionLinearGradientBrush;
using Shape = Composition::CompositionSpriteShape;
using Visual = Composition::Visual;
using Element = X::FrameworkElement;
using D2DPath = winrt::com_ptr<ID2D1PathGeometry>;
using Vector = winrt::Windows::Foundation::Numerics::float2;

Options options;
std::atomic<bool> resolved;
bool iconUnsupported{};

// A nested message loop can service teardown before its caller returns.
// Count both callbacks and UI work, including the next hook in the chain.
struct ActiveCall {
    inline static std::atomic_uint count{};
    ActiveCall() { ++count; }
    ~ActiveCall() { --count; }
};

// Resolve the taskbar host only for the two opt-in features. Nothing here
// is hooked: the two getters return MSVC shared_ptr<TaskbarHost> by value.
struct Host {
    using Getter = void* (WINAPI*)(void*, void**);
    void* primarySite{};
    void* secondarySite{};
    Getter primary{};
    Getter secondary{};
    void (WINAPI* release)(void*){};
    void* height{};
    unsigned elementOffset{};

    bool Resolve() {
        const auto module = GetModuleHandleW(L"taskbar.dll");
        if (!module) return false;
        // taskbar.dll
        WindhawkUtils::SYMBOL_HOOK symbols[] = {
            {{LR"(const CTaskBand::`vftable'{for `ITaskListWndSite'})"}, &primarySite},
            {{LR"(public: virtual class std::shared_ptr<class TaskbarHost> __cdecl CTaskBand::GetTaskbarHost(void)const )"}, &primary},
            {{LR"(const CSecondaryTaskBand::`vftable'{for `ITaskListWndSite'})"}, &secondarySite, nullptr, true},
            {{LR"(public: virtual class std::shared_ptr<class TaskbarHost> __cdecl CSecondaryTaskBand::GetTaskbarHost(void)const )"}, &secondary, nullptr, true},
            {{LR"(public: void __cdecl std::_Ref_count_base::_Decref(void))"}, &release},
            {{LR"(public: int __cdecl TaskbarHost::FrameHeight(void)const )"}, &height},
        };
        if (!WindhawkUtils::HookSymbols(module, symbols, std::size(symbols))) return false;
        // FrameHeight accesses the XAML frame. Accept only known instructions
        // that encode its field offset, never guess an offset on a new build.
#if defined(_M_X64)
        const auto p = static_cast<const BYTE*>(height);
        if (p[0] == 0x48 && p[1] == 0x83 && p[2] == 0xec &&
            p[4] == 0x48 && p[5] == 0x83 && p[6] == 0xc1) elementOffset = p[7];
#elif defined(_M_ARM64)
        const auto p = static_cast<const DWORD*>(height);
        if (p[0] == 0xd503237f && (p[1] & 0xffc07fff) == 0xa9807bfd &&
            p[2] == 0x910003fd && (p[3] & 0xfff00fe0) == 0xf8400c00)
            elementOffset = (p[3] >> 12) & 511;
#endif
        return elementOffset && elementOffset < 128 && elementOffset % sizeof(void*) == 0;
    }

    Element Frame(HWND bar, bool second) const {
        const auto get = second ? secondary : primary;
        const auto site = second ? secondarySite : primarySite;
        const auto band = second ? FindWindowExW(bar, nullptr, L"WorkerW", nullptr) :
                                 static_cast<HWND>(GetPropW(bar, L"TaskbandHWND"));
        if (!get || !site || !band || GetWindowThreadProcessId(band, nullptr) != GetCurrentThreadId())
            return nullptr;
        auto ptr = reinterpret_cast<void**>(GetWindowLongPtrW(band, 0));
        if (!ptr) return nullptr;
        MEMORY_BASIC_INFORMATION mem{};
        if (!VirtualQuery(ptr, &mem, sizeof(mem)) || mem.State != MEM_COMMIT ||
            (mem.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return nullptr;
        const auto remaining = mem.RegionSize - (reinterpret_cast<uintptr_t>(ptr) -
                                                  reinterpret_cast<uintptr_t>(mem.BaseAddress));
        const auto end = ptr + std::min<size_t>(20, remaining / sizeof(void*));
        auto self = std::find(ptr, end, site);
        if (self == end) return nullptr;
        void* shared[2]{};
        get(self, shared);
        Element frame{nullptr};
        if (shared[0] && shared[1]) {
            const auto object = *reinterpret_cast<IUnknown**>(static_cast<BYTE*>(shared[0]) + elementOffset);
            if (object) object->QueryInterface(winrt::guid_of<Element>(), winrt::put_abi(frame));
        }
        if (shared[1]) release(shared[1]);
        return frame;
    }
} host;

Element Find(X::DependencyObject const& parent, bool icon) {
    using Tree = X::Media::VisualTreeHelper;
    const int count = Tree::GetChildrenCount(parent);
    for (int i = 0; i < count; ++i) {
        const auto child = Tree::GetChild(parent, i);
        if (auto element = child.try_as<Element>()) {
            if (icon ? element.Name() == L"Icon" :
                (winrt::get_class_name(element) == L"Taskbar.ExperienceToggleButton" &&
                 X::Automation::AutomationProperties::GetAutomationId(element) == L"StartButton")) return element;
        }
        if (auto found = Find(child, icon)) return found;
    }
    return nullptr;
}

// Apartment-bound adapter used synchronously by CompositionPath. Never
// attach a path to Explorer if it retains a reference to our COM object.
struct GeometrySource : winrt::implements<GeometrySource, winrt::non_agile,
        winrt::no_weak_ref, winrt::Windows::Graphics::IGeometrySource2D, IQuickLinkGeometryInterop> {
    D2DPath path;
    inline static std::atomic_uint live{};
    explicit GeometrySource(D2DPath value) : path(std::move(value)) { ++live; }
    static void final_release(std::unique_ptr<GeometrySource> self) noexcept {
        self.reset();
        --live;
    }
    HRESULT STDMETHODCALLTYPE GetGeometry(ID2D1Geometry** result) noexcept override {
        if (!result) return E_POINTER;
        *result = path.get();
        path->AddRef();
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE TryGetGeometryUsingFactory(ID2D1Factory*, ID2D1Geometry** result) noexcept override {
        if (!result) return E_POINTER;
        *result = nullptr;
        return E_NOTIMPL;
    }
};

Composition::CompositionPath MakePath(ID2D1Factory& factory, Tile tile, Icon style) {
    D2DPath path;
    winrt::com_ptr<ID2D1GeometrySink> sink;
    winrt::check_hresult(factory.CreatePathGeometry(path.put()));
    winrt::check_hresult(path->Open(sink.put()));
    const auto point = [&](Point pt) {
        const auto p = tile.Local(pt, style);
        return D2D1_POINT_2F{p.x, p.y};
    };
    const std::span<const Curve> curves = style == Icon::Rotation ?
        std::span<const Curve>(rotation) : std::span<const Curve>(cutouts);
    sink->BeginFigure(point(curves.front().from), D2D1_FIGURE_BEGIN_FILLED);
    for (const auto& curve : curves) {
        if (&curve != curves.data()) sink->AddLine(point(curve.from));
        const D2D1_BEZIER_SEGMENT segment{point(curve.a), point(curve.b), point(curve.to)};
        sink->AddBezier(&segment);
    }
    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    winrt::check_hresult(sink->Close());
    // The taskbar creates paths serially. Drop our reference first so that
    // only an actual retained source can prevent publication of this path.
    Composition::CompositionPath result{nullptr};
    try {
        result = Composition::CompositionPath(winrt::make<GeometrySource>(std::move(path)));
    } catch (...) {
        if (!GeometrySource::live) throw;
    }
    if (GeometrySource::live) {
        iconUnsupported = true;
        Wh_Log(L"Composition retained a Start geometry source, disabling custom icons");
        return nullptr;
    }
    return result;
}

struct Layer {
    Shape shape;
    Composition::CompositionGeometry original;
    Composition::CompositionGeometry replacement;
    Brush brush;
    Vector offset;
    Vector shifted;

    void Restore() const noexcept {
        try {
            if (shape.Geometry() == replacement) shape.Geometry(original);
            if (brush && brush.Offset() == shifted) brush.Offset(offset);
        } catch (...) { Wh_Log(L"Start button layer was disconnected"); }
    }
};

void Collect(Composition::CompositionShape const& node, std::vector<Shape>& shapes) {
    if (auto group = node.try_as<Composition::CompositionContainerShape>()) {
        for (auto child : group.Shapes()) Collect(child, shapes);
    } else if (auto shape = node.try_as<Shape>()) {
        shapes.push_back(shape);
    }
}

void Collect(Visual const& visual, std::vector<Shape>& shapes) {
    if (auto canvas = visual.try_as<Composition::ShapeVisual>())
        for (auto node : canvas.Shapes()) Collect(node, shapes);
    if (auto container = visual.try_as<Composition::ContainerVisual>())
        for (auto child : container.Children()) Collect(child, shapes);
}

struct Pane {
    Shape shape;
    Composition::CompositionGeometry geometry;
    Tile tile;
    Brush gradient;
};

// An animated player may build its children in stages, or replace them
// inside the same root. Discovery is read-only and needs no D2D resources.
std::vector<Pane> FindPanes(Visual const& root) {
    if (!root || root.Size() != Vector{24, 24}) return {};
    std::vector<Shape> shapes;
    Collect(root, shapes);
    LogoLayout layout;
    std::vector<Pane> panes;
    panes.reserve(shapes.size());
    for (const auto& shape : shapes) {
        const auto m = shape.TransformMatrix();
        const Tile tile{m.m11, m.m12, m.m21, m.m22, m.m31, m.m32};
        const auto old = shape.Geometry();
        const auto fill = shape.FillBrush();
        auto brush = fill ? fill.try_as<Brush>() : nullptr;
        const bool filledPath = old && old.try_as<Composition::CompositionPathGeometry>() &&
                                !shape.StrokeBrush() && fill &&
                                (brush || fill.try_as<Composition::CompositionColorBrush>());
        if (layout.Include(tile, filledPath)) panes.push_back({shape, old, tile, brush});
    }
    if (!layout.Complete()) panes.clear();
    return panes;
}

// Prepare all animation states before touching the live tree.
bool Customize(Visual const& root, Icon style, const std::vector<Pane>& panes,
               std::vector<Layer>& layers) {
    if (panes.empty()) return false;
    winrt::com_ptr<ID2D1Factory> factory;
    winrt::check_hresult(D2D1CreateFactory(D2D1_FACTORY_TYPE_MULTI_THREADED, factory.put()));
    std::vector<Layer> batch;
    batch.reserve(panes.size());
    for (const auto& [shape, observed, tile, gradient] : panes) {
        // Refresh may just have restored our previous replacement.
        const auto old = shape.Geometry();
        const auto brush = style == Icon::Rotation ? gradient : nullptr;
        const auto offset = brush ? brush.Offset() : Vector{};
        const auto delta = tile.GradientShift();
        auto path = MakePath(*factory.get(), tile, style);
        if (!path) return false;
        const auto geometry = root.Compositor().CreatePathGeometry(path);
        batch.push_back({shape, old, geometry, brush, offset, {offset.x + delta.x, offset.y + delta.y}});
    }
    layers.swap(batch);
    try {
        for (const auto& layer : layers) {
            layer.shape.Geometry(layer.replacement);
            if (layer.brush) layer.brush.Offset(layer.shifted);
        }
    } catch (...) {
        for (const auto& layer : layers) layer.Restore();
        layers.clear();
        throw;
    }
    return true;
}

// InputHost owns its window procedure and rejects subclassing. Filter only
// the taskbar thread's queued mouse messages, while the swap is enabled.
struct Binding {
    HWND taskbar{};
    bool secondary{};
    Element button{nullptr};
    HWND input{};
    LPARAM route{};
    Gesture gesture;
    AP::AutomationPeer peer{nullptr};
    AV::IToggleProvider toggle{nullptr};
    bool routingFailed{};
    Element icon{nullptr};
    Visual root{nullptr};
    X::ElementTheme appliedTheme{};
    std::vector<Layer> layers;

    void ClearIcon() noexcept {
        for (const auto& layer : layers) layer.Restore();
        layers.clear();
        root = nullptr;
        icon = nullptr;
    }

    void UpdateVisual(Visual const& next, X::ElementTheme theme) {
        const auto panes = FindPanes(next);
        if (next == root && theme == appliedTheme &&
            std::ranges::equal(panes, layers, [](const Pane& pane, const Layer& layer) {
                return pane.shape == layer.shape && pane.geometry == layer.replacement &&
                       (options.icon != Icon::Rotation || pane.gradient == layer.brush);
            })) return;
        for (const auto& layer : layers) layer.Restore();
        layers.clear();
        root = nullptr;
        if (!next) return;
        const bool changed = Customize(next, options.icon, panes, layers);
        root = next;
        appliedTheme = theme;
        if (!changed) Wh_Log(L"Unrecognized Windows Start animation, keeping the original icon");
    }

    void RefreshIcon() {
        if (!icon || !icon.IsLoaded()) icon = Find(button, true);
        const auto next = icon ? X::Hosting::ElementCompositionPreview::GetElementChildVisual(icon) : nullptr;
        UpdateVisual(next, button.ActualTheme());
    }

    Bounds ScreenBounds(Element const& element) const {
        POINT origin{};
        if (!ClientToScreen(taskbar, &origin)) return {};
        const auto root = element.XamlRoot();
        if (!root) return {};
        const auto transform = element.TransformToVisual(nullptr);
        if (!transform) return {};
        const auto rect = transform.TransformBounds({0, 0, static_cast<float>(element.ActualWidth()),
                                                    static_cast<float>(element.ActualHeight())});
        return Bounds{rect.X, rect.Y, rect.Width, rect.Height}.OnScreen(
            origin.x, origin.y, static_cast<float>(root.RasterizationScale()));
    }

    bool Contains(POINT pt) const {
        const auto element = button;
        const auto candidate = peer;
        if (!element || !element.IsLoaded() || !element.IsHitTestVisible() ||
            element.Visibility() != X::Visibility::Visible || !candidate || !toggle ||
            !candidate.IsEnabled() || candidate.IsOffscreen()) return false;
        return ScreenBounds(element).Contains(pt.x, pt.y);
    }

    bool Handle(HWND window, POINT point, unsigned which, bool down) {
        if (routingFailed || !input || input != window || (!down && !gesture.button)) return false;
        const auto id = route;
        const bool inside = Contains(point);
        if (input != window || route != id || unloading) return false;
        const auto action = down ? gesture.Down(which, inside) : gesture.Up(which, inside);
        if (action == Action::Pass) return false;
        if (action == Action::Consume) return true;
        if (!PostMessageW(trayWindow, setupMessage, action == Action::Start ? toggleStart : showQuickLink, id)) {
            // The down was already consumed. Never invoke UIA from the hook.
            routingFailed = true;
            Wh_Log(L"Could not queue Start action (%lu), reverting to Windows", GetLastError());
        }
        return true;
    }

    void RunAction(LPARAM id, bool openStart) {
        const auto context = peer;
        const auto start = toggle;
        const auto element = button;
        if (!context || !start || routingFailed || !element || !element.IsLoaded() ||
            route != id || unloading) return;
        try {
            if (openStart) start.Toggle();
            else context.ShowContextMenu();
        } catch (...) {
            // Keep the original action as a one-time fallback for this button.
            if (unloading || route != id) return;
            routingFailed = true;
            Wh_Log(L"Start button routing unavailable, reverting to Windows");
            if (openStart) context.ShowContextMenu();
            else start.Toggle();
        }
    }

    void ClearInput() noexcept {
        route = 0;
        input = nullptr;
        gesture = {};
        peer = nullptr;
        toggle = nullptr;
        routingFailed = false;
    }

    void RefreshInput() {
        if (input && GetWindowThreadProcessId(input, nullptr) == GetCurrentThreadId()) return;
        ClearInput();
        auto candidate = AP::FrameworkElementAutomationPeer::CreatePeerForElement(button);
        if (!candidate || !candidate.try_as<AP::IAutomationPeer3>()) return;
        auto pattern = candidate.GetPattern(AP::PatternInterface::Toggle);
        auto provider = pattern ? pattern.try_as<AV::IToggleProvider>() : nullptr;
        if (!provider) return;
        const auto rect = ScreenBounds(button);
        if (rect.width <= 0 || rect.height <= 0) return;
        struct Hit { POINT center; HWND found; };
        Hit hit{{static_cast<LONG>(rect.x + rect.width / 2),
                 static_cast<LONG>(rect.y + rect.height / 2)}, nullptr};
        EnumChildWindows(taskbar, [](HWND child, LPARAM context) -> BOOL {
            auto& target = *reinterpret_cast<Hit*>(context);
            wchar_t name[80]{};
            RECT bounds{};
            if (GetWindowThreadProcessId(child, nullptr) != GetCurrentThreadId() ||
                !GetClassNameW(child, name, ARRAYSIZE(name)) ||
                wcscmp(name, L"Windows.UI.Input.InputSite.WindowClass") != 0 ||
                !GetWindowRect(child, &bounds)) return TRUE;
            // On Windows 11 the InputSite may have no surface of its own.
            // Its containing XAML bridge covers the taskbar in screen pixels.
            if (IsRectEmpty(&bounds)) {
                const auto bridge = GetParent(child);
                if (!bridge || !GetClassNameW(bridge, name, ARRAYSIZE(name)) ||
                    wcscmp(name, L"Windows.UI.Composition.DesktopWindowContentBridge") != 0 ||
                    !GetWindowRect(bridge, &bounds)) return TRUE;
            }
            if (!PtInRect(&bounds, target.center)) return TRUE;
            target.found = child;
            return FALSE;
        }, reinterpret_cast<LPARAM>(&hit));
        if (hit.found) {
            // Queued actions must not survive a rebind, even if the same
            // HWND is reused after a settings change or a module reload.
            LARGE_INTEGER stamp;
            QueryPerformanceCounter(&stamp);
            route = static_cast<LPARAM>(stamp.QuadPart);
            input = hit.found;
            peer = candidate;
            toggle = provider;
        }
    }

    void Refresh() {
        if (!button || !button.IsLoaded()) {
            ClearInput();
            ClearIcon();
            auto frame = host.Frame(taskbar, secondary);
            if (!frame) return;
            auto xaml = frame.XamlRoot();
            if (!xaml || !xaml.Content()) return;
            button = Find(xaml.Content(), false);
            if (!button) return;
        }
        if (options.leftClick) {
            try { RefreshInput(); }
            catch (...) { Wh_Log(L"Could not attach Start mouse handler"); }
        }
        if (!iconUnsupported && options.icon != Icon::Default) RefreshIcon();
    }

    ~Binding() { ClearInput(); ClearIcon(); }
};

[[clang::no_destroy]] std::optional<std::vector<std::shared_ptr<Binding>>> bindings;
UINT_PTR Timer() { return reinterpret_cast<UINT_PTR>(&bindings); }
HHOOK inputHook{};

void RunAction(LPARAM id, bool openStart) noexcept {
    if (!id || unloading || !options.leftClick || !bindings) return;
    std::shared_ptr<Binding> target;
    for (const auto& item : *bindings)
        if (item->route == id) target = item;
    try {
        if (target) target->RunAction(id, openStart);
    } catch (...) { Wh_Log(L"Could not run Start action"); }
}

void CancelGestures() noexcept {
    if (bindings) for (const auto& binding : *bindings) binding->gesture = {};
}

LRESULT CALLBACK OnMouse(int code, WPARAM message, LPARAM data) noexcept {
    ActiveCall call;
    const auto pass = [&] { return CallNextHookEx(nullptr, code, message, data); };
    if (code != HC_ACTION || unloading || !options.leftClick || !bindings) return pass();
    const bool left = message == WM_LBUTTONDOWN || message == WM_LBUTTONDBLCLK || message == WM_LBUTTONUP;
    const bool right = message == WM_RBUTTONDOWN || message == WM_RBUTTONDBLCLK || message == WM_RBUTTONUP;
    if (!left && !right) return pass();
    const auto& mouse = *reinterpret_cast<const MOUSEHOOKSTRUCT*>(data);
    // Leave mouse messages promoted from touch or pen to XAML.
    if ((mouse.dwExtraInfo & 0xffffff00u) == 0xff515700u) return pass();
    INPUT_MESSAGE_SOURCE source{};
    if (GetCurrentInputMessageSource(&source) &&
        (source.deviceType == IMDT_PEN || source.deviceType == IMDT_TOUCH)) return pass();

    const bool down = message != WM_LBUTTONUP && message != WM_RBUTTONUP;
    std::shared_ptr<Binding> target;
    for (const auto& binding : *bindings) {
        if (binding->input && binding->input == mouse.hwnd) target = binding;
        else binding->gesture = {};
    }
    // UI Automation may pump a nested settings change or tray teardown.
    try {
        if (target && target->Handle(mouse.hwnd, mouse.pt, left ? 1 : 2, down)) return 1;
    } catch (...) { Wh_Log(L"Could not route Start mouse input"); }
    return pass();
}

void RemoveInputHook(bool report = true) noexcept {
    if (!inputHook) return;
    if (UnhookWindowsHookEx(inputHook)) {
        inputHook = nullptr;
        return;
    }
    const auto error = GetLastError();
    if (error == ERROR_INVALID_HOOK_HANDLE || error == ERROR_HOOK_NOT_INSTALLED)
        inputHook = nullptr;
    else if (report)
        Wh_Log(L"Cannot remove Start mouse hook (%lu)", error);
}

// The engine calls BeforeUninit off the taskbar thread. After detaching,
// finish any outer UI calls and releases before the module can be unloaded.
// A timeout cannot make a live hook or an outstanding COM vtable safe.
void Drain() noexcept {
    unsigned waits = 0;
    for (;;) {
        if (!ActiveCall::count) {
            RemoveInputHook(false);
            if (!inputHook && !ActiveCall::count && !GeometrySource::live) return;
        }
        if (++waits == 100)
            Wh_Log(L"Waiting for taskbar callbacks or geometry sources to be released");
        Sleep(waits < 100 ? 10 : 100);
    }
}

void Refresh() noexcept {
    if (!bindings || unloading) return;
    // Releasing XAML can dispatch nested input. Finish the vector mutation
    // before releasing the removed binding, even on a secondary taskbar.
    for (auto it = bindings->begin(); it != bindings->end();) {
        if (GetWindowThreadProcessId((*it)->taskbar, nullptr) == GetCurrentThreadId()) {
            ++it;
            continue;
        }
        auto retired = std::move(*it);
        it = bindings->erase(it);
        retired->ClearInput();
        retired->ClearIcon();
    }
    EnumThreadWindows(GetCurrentThreadId(), [](HWND window, LPARAM) -> BOOL {
        wchar_t name[48]{};
        if (!GetClassNameW(window, name, ARRAYSIZE(name))) return TRUE;
        const bool secondary = !_wcsicmp(name, L"Shell_SecondaryTrayWnd");
        if (!secondary && _wcsicmp(name, L"Shell_TrayWnd")) return TRUE;
        try {
            auto it = std::ranges::find_if(*bindings, [=](auto const& p) { return p->taskbar == window; });
            if (it == bindings->end()) {
                auto& entry = bindings->emplace_back(std::make_shared<Binding>());
                entry->taskbar = window;
                entry->secondary = secondary;
                it = std::prev(bindings->end());
            }
            auto binding = *it;
            binding->Refresh();
        } catch (...) { Wh_Log(L"Could not refresh Start button"); }
        return TRUE;
    }, 0);
}

void Apply(HWND window, Options next) noexcept {
    if (iconUnsupported) next.icon = Icon::Default;
    if (!next.leftClick) RemoveInputHook();
    if (options == next) return;
    if (next.leftClick && !inputHook) {
        inputHook = SetWindowsHookExW(WH_MOUSE, OnMouse, nullptr, GetCurrentThreadId());
        if (!inputHook) {
            Wh_Log(L"Could not observe taskbar input");
            next.leftClick = false;
        }
    }
    const auto previous = std::exchange(options, next);
    if (!next.Active()) {
        KillTimer(window, Timer());
        if (auto retired = std::exchange(bindings, std::nullopt)) {
            for (const auto& item : *retired) {
                item->ClearInput();
                item->ClearIcon();
            }
        }
    } else if (!bindings) {
        bindings.emplace();
        // Theme, DPI and display changes can replace the animated visual.
        SetTimer(window, Timer(), 1000, nullptr);
    } else {
        for (const auto& item : *bindings) {
            if (!next.leftClick && previous.leftClick) item->ClearInput();
            if (previous.icon != next.icon && previous.icon != Icon::Default) item->ClearIcon();
        }
    }
}

// XAML can pump settings or teardown while we are enumerating the bindings.
// Apply the latest request after the current pass, never invalidate its iterators.
void Configure(HWND window, Options next, bool timer = false) noexcept {
    static bool updating;
    static std::optional<Options> pending;
    if (updating) {
        if (!timer) pending = next;
        return;
    }
    updating = true;
    do {
        pending.reset();
        Apply(window, unloading ? Options{} : next);
        if (options.Active()) Refresh();
        if (iconUnsupported && options.icon != Icon::Default)
            Apply(window, {options.leftClick, Icon::Default});
        if (pending) next = *pending;
    } while (pending);
    updating = false;
}
}  // namespace StartButton
