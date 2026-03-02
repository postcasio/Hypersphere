declare interface UITextOptions {
    /** Initial text content. */
    text: string;
    /** Optional color */
    color?: Vec4;
    /** Align text assuming a frame */
    alignToFrame?: boolean;
    /** Optional font size */
    fontSize?: number;
}

declare class UIText extends UIWidget {
    text: string;
    color?: Vec4;
    alignToFrame: boolean;
    fontSize: number;

    constructor(options: UITextOptions);
}

/** Options for UITexture widget. */
declare interface UITextureOptions {
    /** ImGUITexture instance to display. */
    texture?: ImGUITexture;
    /** Display extent in pixels. */
    extent?: UVec2;
    /** Optional rounding of the texture corners in pixels. */
    rounding?: number;
    /** Render a border around the texture */
    border?: boolean;
    /** Render a label on top of the texture */
    label?: string;
}

/** Texture widget rendering an ImGUITexture via ImGui::Image. */
declare class UITexture extends UIWidget {
    /** ImGUITexture backing this widget (or undefined). */
    texture?: ImGUITexture;
    /** Display extent (width/height in pixels). */
    extent: UVec2;
    /** Rounding of the texture corners in pixels. */
    rounding: number;
    /** Whether to render a border around the texture. */
    border: boolean;
    /** Whether to render a label on top of the texture. */
    label: string;


    constructor(options?: UITextureOptions);

    /** Render the texture. Optional "extent" Vec2 overrides the widget's stored extent. */
    render(extent?: Vec2): void;
}

// UITextField: input widget with id, value, and onChange callback
declare interface UITextFieldOptions {
    /** Identifier for ImGui label or field. */
    id: string;
    /** Initial value shown in the text field. */
    value?: string | (() => string);
    /** Callback invoked when the value changes. Receives the new value. */
    onChange?: (value: string) => void;
    /** Read only flag; if true, the text field is not editable. */
    readOnly?: boolean;
    /** Optional width in pixels passed to ImGui::SetNextItemWidth before rendering the text field. */
    width?: number;
    /** Event that is fired when Enter is pressed in the text field */
    onEnter?: () => void;
}

declare class UITextField extends UIWidget {
    /** Current value of the text field. */
    value: string | (() => string);
    /** Optional change callback. Setting this replaces the existing callback. */
    onChange?: (value: string) => void;
    /** Read-only id string provided at construction. */
    readonly id: string;
    /** Whether the text field is read-only (not editable). */
    readOnly: boolean;
    width: number;
    /** Optional onEnter callback. Setting this replaces the existing callback. */
    onEnter?: () => void;

    /** Construct a UITextField with optional options. */
    constructor(options?: UITextFieldOptions);

    /** Render the widget (called by the engine's UI pass). */
    render(): void;
}

// Select field: dropdown with options array and selected index
declare interface UISelectFieldOptions<T> {
    /** Identifier for ImGui label. */
    id: string;
    /** Array of option strings for the dropdown. */
    options: string[] | [T, string][];
    /** Initial selected index (0-based). */
    selectedIndex?: number;
    /** Callback invoked when selection changes; receives the new selected index. */
    onChangeIndex?: (index: number) => void;
    /** Callback invoked when selection changes; receives the new selected value. */
    onChange?: (value: T) => void;
    /** Optional width in pixels passed to ImGui::SetNextItemWidth before rendering the combo. */
    width?: number;
    /** Value **/
    value?: T | (() => T);
}

declare type UISelectOption<T> = [T, string];

declare class UISelectField<T = any> extends UIWidget {
    /** Copy of the option strings. */
    options: UISelectOption<T>[];
    /** Currently selected index (-1 when no selection). */
    selectedIndex: number;
    /** Current value */
    value: T | (() => T);
    /** Optional change callback. */
    onChangeIndex?: (index: number) => void;
    onChange?: (value: T) => void;

    /** Read-only id string provided at construction. */
    readonly id: string;

    /** Construct a UISelectField with optional options. */
    constructor(options: UISelectFieldOptions<T>);

    /** Render the widget (called by the engine's UI pass). */
    render(): void;
}

// UIButton: simple clickable button with label and onClick callback
declare interface UIButtonOptions {
    /** Identifier for ImGui label. */
    id: string;
    /** Button label text. */
    label: string;
    /** Callback invoked when the button is clicked. */
    onClick?: () => void;
    /** Render the button in the active state */
    active?: boolean;
}

declare class UIButton extends UIWidget {
    /** Text shown on the button. */
    label: string;
    /** Optional click callback. Setting this replaces the existing callback. */
    onClick?: () => void;
    /** Read-only id string provided at construction. */
    readonly id: string;

    /** Construct a UIButton with optional options. */
    constructor(options?: UIButtonOptions);

    /** Render the widget (called by the engine's UI pass). */
    render(): void;

    /** Programmatically trigger a click (calls onClick if set). */
    click(): void;

    /** Whether the button is rendered in the active state. */
    active: boolean;
}

// UICheckbox: toggleable checkbox with label and onChange callback
declare interface UICheckboxOptions {
    /** Identifier for ImGui label. */
    id: string;
    /** Checkbox label text. */
    label?: string;
    /** Initial checked state. */
    checked?: boolean | (() => boolean);
    /** Callback invoked when the checkbox value changes; receives the new checked boolean. */
    onChange?: (checked: boolean) => void;
}

declare class UICheckbox extends UIWidget {
    /** Text shown next to the checkbox. */
    label?: string;
    /** Current checked state of the checkbox. */
    checked: boolean | (() => boolean);
    /** Optional change callback. Setting this replaces the existing callback. */
    onChange?: (checked: boolean) => void;
    /** Read-only id string provided at construction. */
    readonly id: string;

    /** Construct a UICheckbox with optional options. */
    constructor(options?: UICheckboxOptions);

    /** Render the widget (called by the engine's UI pass). */
    render(): void;

    /** Programmatically toggle the checkbox (calls onChange if set). */
    click(): void;
}

// --- UI Field types (Vec2/Vec3/Vec4 and numeric fields) ---

/** Options common to vector-based fields. */
interface UIVecFieldOptions<T> {
    /** Optional identifier used as the ImGui label. */
    id: string;
    /** Initial value (Vec2/Vec3/Vec4). */
    value?: T | (() => T);
    /** Callback invoked when the value changes; receives the new vector object. */
    onChange?: (value: T) => void;
    /** If true, enables drag input instead of text input. */
    drag?: boolean;
    /** Width in pixels of the field */
    width?: number;

    min?: number;
    max?: number;
    step?: number;
}

/** Options for integer scalar fields. */
declare interface UIIntFieldOptions {
    id: string;
    value?: number | (() => number);
    drag?: boolean;
    min?: number; // integer
    max?: number; // integer
    step?: number; // integer
    onChange?: (value: number) => void;
    readOnly?: boolean;
    /** Optional width in pixels passed to ImGui::SetNextItemWidth before rendering the text field. */
    width?: number;
}

/** Options for floating-point scalar fields. */
declare interface UIFloatFieldOptions {
    id: string;
    value?: number | (() => number);
    drag?: boolean;
    min?: number;
    max?: number;
    step?: number;
    onChange?: (value: number) => void;
    readOnly?: boolean;
    /** Optional width in pixels passed to ImGui::SetNextItemWidth before rendering the text field. */
    width?: number;
}

/** Floating-point Vec2 input field (ImGui InputFloat2 semantics). */
declare class UIVec2Field extends UIWidget {
    value: Vec2 | (() => Vec2);
    readonly id: string;
    min: number;
    max: number;
    step: number;
    width: number;
    onChange?: (value: Vec2) => void;

    constructor(options?: UIVecFieldOptions<Vec2>);

    render(): void;
}

/** Floating-point Vec3 input field. */
declare class UIVec3Field extends UIWidget {
    value: Vec3 | (() => Vec3);
    readonly id: string;
    min: number;
    max: number;
    step: number;
    width: number;
    onChange?: (value: Vec3) => void;

    constructor(options?: UIVecFieldOptions<Vec3>);

    render(): void;
}

/** Floating-point Vec4 input field. */
declare class UIVec4Field extends UIWidget {
    value: Vec4 | (() => Vec4);
    readonly id: string;
    min: number;
    max: number;
    step: number;
    width: number;
    onChange?: (value: Vec4) => void;

    constructor(options?: UIVecFieldOptions<Vec4>);

    render(): void;
}

declare class UIQuatField extends UIWidget {
    value: Quat | (() => Quat);
    readonly id: string;
    min: number;
    max: number;
    step: number;
    width: number;
    onChange?: (value: Quat) => void;

    constructor(options?: UIVecFieldOptions<Quat>);

    render(): void;
}

/** Unsigned integer Vec2 input field (values are Vec2 objects but treated as unsigned ints). */
declare class UIUVec2Field extends UIWidget {
    value: UVec2 | (() => UVec2);
    readonly id: string;
    min: number;
    max: number;
    step: number;
    width: number;
    onChange?: (value: UVec2) => void;

    constructor(options?: UIVecFieldOptions<UVec2>);

    render(): void;
}

/** Unsigned integer Vec3 input field. */
declare class UIUVec3Field extends UIWidget {
    value: UVec3 | (() => UVec3);
    readonly id: string;
    min: number;
    max: number;
    step: number;
    width: number;
    onChange?: (value: UVec3) => void;

    constructor(options?: UIVecFieldOptions<UVec3>);

    render(): void;
}

/** Unsigned integer Vec4 input field. */
declare class UIUVec4Field extends UIWidget {
    value: UVec4 | (() => UVec4);
    readonly id: string;
    min: number;
    max: number;
    step: number;
    width: number;
    onChange?: (value: UVec4) => void;

    constructor(options?: UIVecFieldOptions<UVec4>);

    render(): void;
}

/** Signed integer Vec2 input field. */
declare class UIIVec2Field extends UIWidget {
    value: IVec2 | (() => IVec2);
    readonly id: string;
    min: number;
    max: number;
    step: number;
    width: number;
    onChange?: (value: IVec2) => void;

    constructor(options?: UIVecFieldOptions<IVec2>);

    render(): void;
}

/** Signed integer Vec3 input field. */
declare class UIIVec3Field extends UIWidget {
    value: IVec3 | (() => IVec3);
    readonly id: string;
    min: number;
    max: number;
    step: number;
    width: number;
    onChange?: (value: IVec3) => void;

    constructor(options?: UIVecFieldOptions<IVec3>);

    render(): void;
}

/** Signed integer Vec4 input field. */
declare class UIIVec4Field extends UIWidget {
    value: IVec4 | (() => IVec4);
    readonly id: string;
    min: number;
    max: number;
    step: number;
    width: number;
    onChange?: (value: IVec4) => void;

    constructor(options?: UIVecFieldOptions<IVec4>);

    render(): void;
}

/** Integer scalar input field. */
declare class UIIntField extends UIWidget {
    value: number | (() => number);
    readonly id: string;
    min: number;
    max: number;
    step: number;
    drag: boolean;
    onChange?: (value: number) => void;
    readOnly: boolean;
    width: number;

    constructor(options?: UIIntFieldOptions);

    render(): void;
}

/** Floating-point scalar input field. */
declare class UIFloatField extends UIWidget {
    value: number | (() => number);
    readonly id: string;
    min: number;
    max: number;
    step: number;
    drag: boolean;
    onChange?: (value: number) => void;
    readOnly: boolean;
    width: number;

    constructor(options?: UIFloatFieldOptions);

    render(): void;
}

/**
 * UI base widget exposed by the engine scripting API.
 */
declare class UIWidget {
    constructor();

    /** Render the widget */
    render(...args?: any[]): void;
}

declare interface UIContainerOptions<T extends UIWidget = UIWidget> {
    children?: T[];
}

/**
 * UI container widget which can hold children and render them.
 */
declare class UIContainer<T extends UIWidget = UIWidget> extends UIWidget {
    /** Child widgets contained within this container. */
    children: T[];

    constructor(options?: UIContainerOptions<T>);

    /** Container-level render invoked by the engine; typically renders children. */
    render(...args?: any[]): void;
}

/**
 * Top-level window widget. Mirrors the engine's UIWindow binding.
 * Constructor accepts either a legacy title string or an options object with a `title` field.
 */

declare interface UIWindowOptions {
    title?: string;
    /** Optional UIWindowClass instance providing ImGui window class hints. */
    windowClass?: UIWindowClass;
    /** UIID instance to identify the window. */
    id?: UIID;
    /** Fills the window to the entire application viewport when true. */
    fullScreen?: boolean;
    /** Optional ImGui window flags bitmask created by OR-ing ImGuiWindowFlags members. */
    flags?: UIWindowFlags;
    /** If true, window will not show a close button and is always treated as open. */
    alwaysOpen?: boolean;
    /** Create a DockSpace in this window */
    dockSpace?: boolean;
    /** UIWindowClass instance for the dockspace (if enabled) */
    dockSpaceWindowClass?: UIWindowClass;
    /** UIID instance for the dockspace (if enabled) */
    dockSpaceId?: UIID;
    /** UIDockNode flags for the dockspace (if enabled) */
    dockSpaceFlags?: UIDockNodeFlags;
    /**
     * If true, the window will render with zero internal window padding.
     * Full screen windows and windows with dock spaces will always have no padding.
     * */
    noPadding?: boolean;
    /** Optional children to initialize the window with. */
    children?: UIWidget[];
    /** Optional menu bar */
    menuBar?: UIMenuBar;
}

declare class UIWindow extends UIContainer {
    /** Window title (getter/setter). */
    title: string;
    /** Optional ImGui window class hints wrapper. */
    windowClass?: UIWindowClass;
    /** Optional UIID instance identifying this window. */
    id?: UIID;
    /** ImGui window flags bitmask (uses ImGuiWindowFlags values). */
    flags?: UIWindowFlags;
    /** If true, window will not show a close button and is always treated as open. */
    alwaysOpen?: boolean;
    /** If true, window will be rendered with zero internal ImGui padding */
    noPadding?: boolean;
    /** The actual extent of the window content area in pixels calculated after rendering. */
    readonly extent: UVec2;
    /** If true, the window is currently open and visible. */
    open: boolean;
    /** If true, the window is currently collapsed. */
    collapsed: boolean;
    /** Optional menu bar */
    menuBar?: UIMenuBar;
    /** UIWindowClass instance for the dockspace (if enabled) */
    dockSpaceWindowClass?: UIWindowClass;
    /** UIID instance for the dockspace (if enabled) */
    dockSpaceId?: UIID;

    constructor(options?: UIWindowOptions);

    /** Triggers the window's render; engine will call this during UI pass. */
    render(): void;

    bringToFront(): void;


}


declare interface UIToolbarOptions {
    float?: boolean;
    /** Optional children to populate the toolbar. */
    children?: UIWidget[];
}

/** Horizontal toolbar container that lays out its children inline. */
declare class UIToolbar extends UIContainer {
    /** Construct a UIToolbar with optional styling options. */
    constructor(options?: UIToolbarOptions);

    /** Render the toolbar (called by the engine's UI pass). */
    render(): void;
}

/** Simple layout helper that calls ImGui::SameLine() when rendered. */
declare class UISameLine extends UIWidget {
    /** Construct a UISameLine (no options). */
    constructor();

    /** When rendered, positions following widgets on the same line. */
    render(): void;
}

/** Section container that creates a padded area (uses ImGui style FramePadding) and renders its children. */
declare interface UISectionOptions {
    /** Optional children to populate the section. */
    children?: UIWidget[];
}

declare class UISection extends UIContainer {
    /** Construct a UISection. */
    constructor(options?: UISectionOptions);

    /** Render the section (called by the engine's UI pass). */
    render(): void;
}

/** Options for constructing a UIScrollableContainer. */
declare interface UIScrollableContainerOptions {
    /** Visible width in pixels. If omitted or zero, container auto-sizes. */
    width?: number;
    /** Visible height in pixels. If omitted or zero, container auto-sizes and does not scroll. */
    height?: number;
    /** Optional children for the scrollable container. */
    children?: UIWidget[];
    /** Padding */
    padding?: Vec2;
}

declare class UIScrollableContainer extends UIContainer {
    width: number;
    height: number;

    /** Construct a UIScrollableContainer with optional styling options. */
    constructor(options?: UIScrollableContainerOptions);

    /** Render the scrollable container (called by the engine's UI pass). */
    render(): void;

    scrollToBottom(): void;

    padding: Vec2;
}

declare class ImGUITexture {
    constructor(imageView: ImageView, sampler: Sampler);
}


declare interface UIPropertyItemOptions {
    label: string;
    id: UIID;
    fullWidth?: boolean;
    selectable?: boolean;
    selected?: boolean | (() => boolean);
    onSelect?: (selected: boolean) => void;
    /** Optional children for the property item. */
    children?: UIWidget[];
}

declare interface UIPropertyListOptions {
    heading?: string;
    id?: UIID;
    /** Callback invoked when expanded state changes. Receives the new expanded boolean. */
    onChange?: (expanded: boolean) => void;
    expanded?: boolean;
    /** Optional field widget rendered in the heading's second column. */
    fieldWidget?: UIWidget;
    /** Optional children for the property list. */
    children?: (UIPropertyListNode | UIPropertyListItem)[];
    selectable?: boolean;
    selected?: boolean | (() => boolean);
    onSelect?: (selected: boolean) => void;
    /* Disable full width behavior */
    inline?: boolean;
}

declare class UIPropertyItem extends UIContainer {
    label: string;
    fullWidth: boolean;
    selectable: boolean;
    selected: boolean | (() => boolean);
    /** Optional callback invoked when selection changes. */
    onSelect?: (selected: boolean) => void;
    /** Unique identifier for this property item. */
    readonly id: UIID;

    constructor(options: UIPropertyItemOptions);

    render(depth?: number): void;
}

declare class UIPropertyList extends UIContainer<UIPropertyListNode | UIPropertyListItem> {
    heading?: string;
    id?: UIID;
    expanded: boolean;
    /** Optional callback invoked when expanded changes. */
    onChange?: (expanded: boolean) => void;
    /** Optional widget to render in the heading's second column. */
    fieldWidget?: UIWidget;
    /* Disable full width behavior */
    inline?: boolean;

    constructor(options?: UIPropertyListOptions);

    render(depth?: number): void;
}

/**
 * UI wrapper for ImGui window class hints.
 * Construct with an options object mirroring the native binding.
 */
declare class UIID {
    /** Underlying ImGui ID numeric value. */
    value: number;

    constructor(value: string | number);
}

interface UIWindowClassOptions {
    classId?: UIID;
    parentViewportId?: UIID;
    focusRouteParentWindowId?: UIID;
    viewportFlagsOverrideSet?: UIViewportFlags; // use ImGuiViewportFlags bitmask
    viewportFlagsOverrideClear?: UIViewportFlags; // use ImGuiViewportFlags bitmask
    tabItemFlagsOverrideSet?: UITabItemFlags; // use ImGuiTabItemFlags bitmask
    dockNodeFlagsOverrideSet?: UIDockNodeFlags; // use ImGuiDockNodeFlags bitmask
    dockingAlwaysTabBar?: boolean;
    dockingAllowUnclassed?: boolean;
}

declare class UIWindowClass {
    // Properties mirror the JS getters/setters
    classId: UIID;
    parentViewportId: UIID;
    focusRouteParentWindowId: UIID;
    viewportFlagsOverrideSet: UIViewportFlags;
    viewportFlagsOverrideClear: UIViewportFlags;
    tabItemFlagsOverrideSet: UITabItemFlags;
    dockNodeFlagsOverrideSet: UIDockNodeFlags;
    dockingAlwaysTabBar: boolean;
    dockingAllowUnclassed: boolean;

    constructor(options?: UIWindowClassOptions);
}

/** ImGui viewport flags exposed as a plain JS object with numeric values. */
declare enum UIViewportFlags {
    None,
    NoDecoration,
    TopMost,
    NoTaskBarIcon,
    NoFocusOnAppearing,
    NoInputs,
    NoRendererClear,
    NoAutoMerge,
    CanHostOtherWindows
}

/** ImGui tab item flags exposed as a plain JS object with numeric values. */
declare enum UITabItemFlags {
    None,
    UnsavedDocument,
    SetSelected,
    NoCloseWithMiddleMouseButton,
    NoPushId,
    NoTooltip,
    NoReorder,
    Leading,
    Trailing,
    NoAssumedClosure
}

/** ImGui dock node flags exposed as a plain JS object with numeric values. */
declare enum UIDockNodeFlags {
    None,
    KeepAliveOnly,
    NoDockingOverCentralNode,
    PassthruCentralNode,
    NoDockingSplit,
    NoResize,
    AutoHideTabBar,
    NoUndocking
}

/** Options for creating a UIDockSpace. */
declare interface UIDockSpaceOptions {
    /** UIWindowClass instance providing ImGui window class hints. */
    windowClass: UIWindowClass;
    /** UIID instance to identify the dockspace. */
    id: UIID;
    /** Docking flags */
    flags?: UIDockNodeFlags;
}

/** DockSpace widget (ImGui dock space). */
declare class UIDockSpace extends UIWidget {
    /** Optional ImGui window class hints wrapper. */
    windowClass?: UIWindowClass;
    /** Optional UIID instance identifying this dockspace. */
    id?: UIID;

    /** Construct a UIDockSpace.
     * @param options options for the dockspace
     */
    constructor(options?: UIDockSpaceOptions);

    /** Engine-invoked render hook. */
    render(): void;
}

/** ImGui window flags values exposed by the engine on the global object for building bitmasks. */
declare enum UIWindowFlags {
    None,
    NoTitleBar,
    NoResize,
    NoMove,
    NoScrollbar,
    NoScrollWithMouse,
    NoCollapse,
    AlwaysAutoResize,
    NoBackground,
    NoSavedSettings,
    NoMouseInputs,
    MenuBar,
    HorizontalScrollbar,
    NoFocusOnAppearing,
    NoBringToFrontOnFocus,
    AlwaysVerticalScrollbar,
    AlwaysHorizontalScrollbar,
    NoNavInputs,
    NoNavFocus,
    UnsavedDocument,
    NoDocking,
    NoNav,
    NoDecoration,
    NoInputs
}

/** ImGui drag-drop flags values exposed by the engine on the global object for building bitmasks. */
declare enum UIDragDropFlags {
    None,
    /** Disable preview tooltip for drag source. */
    SourceNoPreviewTooltip,
    /** Do not disable hover on drag source while dragging. */
    SourceNoDisableHover,
    /** Do not hold on items to open tree nodes / collapsing headers while dragging. */
    SourceNoHoldToOpenOthers,
    /** Allow items without an explicit ID to be used as drag sources. */
    SourceAllowNullID,
    /** External drag source (outside ImGui context). */
    SourceExtern,
    /** Automatically expire payload when source is no longer submitted. */
    PayloadAutoExpire,
    /** Hint that payload may not cross ImGui contexts. */
    PayloadNoCrossContext,
    /** Hint that payload may not cross process boundaries. */
    PayloadNoCrossProcess,
    /** Accept payload before delivery (mouse release). */
    AcceptBeforeDelivery,
    /** Do not draw default preview rectangle on drop target. */
    AcceptNoDrawDefaultRect,
    /** Request hiding the source preview tooltip from the drop target. */
    AcceptNoPreviewTooltip,
    /** Convenience combination of AcceptBeforeDelivery | AcceptNoDrawDefaultRect. */
    AcceptPeekOnly,
}

/**
 * Payload provided to UIDropTarget onDrop callbacks.
 */
declare interface UIDropPayload {
    /** Number of bytes in the payload. */
    size: number;
    /** Payload type identifier, if specified on the UIDropTarget. */
    type: string;
    /** Payload data. */
    data: string;
}

declare interface UIDropTargetOptions {
    id: string;
    /** Whether this drop target is currently enabled. Defaults to true. */
    enabled?: boolean;
    /** ImGui payload type filter string, or empty/omitted to accept any. */
    payloadType: string;
    /** ImGui drag-drop flags bitmask. */
    flags?: number;
    /** Callback invoked when a compatible payload is dropped on this target. */
    onDrop?: (payload: UIDropPayload) => void;
    /** Optional children for the drop target. */
    children?: UIWidget[];
}

/**
 * UI drop target container. Accepts drag-drop payloads and forwards them to JS.
 */
declare class UIDropTarget extends UIContainer {
    /** Whether this drop target is currently enabled. */
    enabled: boolean;
    /** ImGui payload type filter string. */
    payloadType: string;
    /** ImGui drag-drop flags bitmask. */
    flags: number;
    /** Callback invoked when a compatible payload is dropped on this target. */
    onDrop?: (payload: UIDropPayload) => void;

    constructor(options?: UIDropTargetOptions);

    /** Renders the drop target and its children. Called by the UI system. */
    render(): void;
}

// Add UIDragSource declarations
interface UIDragSourceOptions {
    id: string;
    /** Whether this drag source is currently enabled. Defaults to true. */
    enabled?: boolean;
    /** ImGui payload type string. */
    payloadType: string;
    /** ImGui drag-drop flags bitmask. */
    flags?: number;
    /** Static payload data (string). If omitted, supply an onDrag callback. */
    data?: string;
    /** Callback invoked when drag starts. Return either a string payload or an object { data: string }. */
    onDrag?: () => string | { data: string };
    children?: UIWidget[];
    dragChild?: UIWidget;
}

declare class UIDragSource extends UIContainer {
    enabled: boolean;
    payloadType: string;
    flags: number;
    data?: string;
    onDrag?: () => string | { data: string };

    constructor(options?: UIDragSourceOptions);

    render(): void;
}

declare enum UITableFlags {
    None,
    Resizable,
    Reorderable,
    Hideable,
    Sortable,
    NoSavedSettings,
    ContextMenuInBody,
    RowBg,
    BordersInnerH,
    BordersOuterH,
    BordersInnerV,
    BordersOuterV,
    BordersH,
    BordersV,
    BordersInner,
    BordersOuter,
    Borders,
    NoBordersInBody,
    NoBordersInBodyUntilResize,
    SizingFixedFit,
    SizingFixedSame,
    SizingStretchProp,
    SizingStretchSame,
    NoHostExtendX,
    NoHostExtendY,
    NoKeepColumnsVisible,
    PreciseWidths,
    NoClip,
    PadOuterX,
    NoPadOuterX,
    NoPadInnerX,
    ScrollX,
    ScrollY,
    SortMulti,
    SortTristate,
}

/** Column flags for UITableColumn. */
declare enum UITableColumnFlags {
    None,
    Disabled,
    DefaultHide,
    DefaultSort,
    WidthStretch,
    WidthFixed,
    NoResize,
    NoClip,
    NoSort,
    NoSortAscending,
    NoSortDescending,
    NoHeaderLabel,
    NoHeaderWidth,
    PreferSortAscending,
    PreferSortDescending,
    IndentEnable,
    IndentDisable,
}

interface UITableColumnOptions {
    heading: string;
    flags?: UITableColumnFlags;
    width?: number;
}

interface UITableOptions {
    columns: UITableColumnOptions[];
    flags?: UITableFlags;
}

declare class UITable extends UIContainer {
    constructor(options: UITableOptions);

    render(): void;
}

declare class UIRow extends UIContainer {
    constructor();

    /** Called by UITable; rowIndex is the 0-based row index. */
    render(rowIndex?: number): void;
}

declare class UICell extends UIContainer {
    constructor();

    /** Called by UIRow; columnIndex is the 0-based column index. */
    render(columnIndex?: number, rowIndex?: number): void;
}

declare interface UIBrickOptions {
    id?: string;
    left: UIWidget;
    /** Optional children for the brick container. */
    children?: UIWidget[];
    width?: number;
    popup?: UIPopup;
}

declare class UIBrick extends UIContainer {
    readonly id: string;
    left?: UIWidget;
    width: number;
    popup?: UIPopup;

    constructor(options: UIBrickOptions);
}

declare enum UIObjectListMode {
    /** Icon grid mode. */
    Icons,
    /** Simple list mode. */
    List,
    /** Details/table mode. */
    Details,
}

declare interface UIObjectListColumn {
    /** Column heading text shown in details mode. */
    header?: string;
    /** Column width in pixels; if omitted or zero the column stretches. */
    width?: number;
}

declare interface UIObjectListOptions {
    /** Optional UIID to identify the list. */
    id?: UIID;
    /** Display mode (0 = icons, 1 = list, 2 = details). */
    mode?: number;
    /** Icon size used by icon/list modes. */
    iconSize?: UVec2;
    /** Column descriptors used by details mode. */
    columns?: UIObjectListColumn[];
    /** Optional children for the object list. */
    children?: UIWidget[];
}

/** Multi-mode object list which can render as an icon grid, simple list, or a details table. */
declare class UIObjectList extends UIContainer {
    /** Optional UIID instance identifying the list. */
    id?: UIID | null;
    /** Current display mode (0 = icons, 1 = list, 2 = details). */
    mode: number;
    /** Icon display size in pixels. */
    iconSize: UVec2;
    /** Column descriptors used in details mode. */
    columns: UIObjectListColumn[];

    constructor(options?: UIObjectListOptions);

    /** Engine-invoked render hook. The list forwards a `mode` integer to its children when rendering. */
    render(): void;
}

/** Options for a single row/item in a UIObjectList. */
declare interface UIObjectListItemOptions {
    /** Label text shown for the item. */
    label: string;
    /** Optional UIID associated with this item. */
    id?: UIID;
    /** Optional icon: either a string path or a UITexture instance. */
    icon?: string | UITexture;
    /** Optional details array used when parent list is in details mode. */
    details?: any[];
    /** Optional callback invoked on selection. */
    onSelect?: (...args: any[]) => any;
    /** Optional drag source configuration for this item (matches UIDragSource options, without children). */
    dragSource?: Omit<UIDragSourceOptions, 'children'>;
    /** Optional children for the object list item. */
    children?: UIWidget[];
    /** Context menu */
    contextMenu?: UIMenu;
}

/** Single item displayed inside a UIObjectList. */
declare class UIObjectListItem extends UIContainer {
    /** Item label text. */
    label: string;
    /** Optional UIID for the item (may be null). */
    readonly id?: UIID | null;
    /** Optional icon (string path or UITexture). */
    icon?: string | UITexture;
    /** Optional details array used in details mode. */
    details?: any[];
    /** Optional selection callback. */
    onSelect?: (...args: any[]) => any;
    /** Optional drag source configuration for this item (matches UIDragSource options, without children). */
    dragSource?: Omit<UIDragSourceOptions, 'children'>;
    /** Context menu */
    contextMenu?: UIMenu;

    constructor(options?: UIObjectListItemOptions);

    /** Render the item. If `mode` is provided the item renders in that mode (0/1/2). */
    render(mode?: number, iconSize?: UVec2): void;
}

declare interface UIHorizontalContainerOptions<T extends UIWidget = UIWidget> {
    id?: string;
    children?: T[];
}

declare class UIHorizontalContainer<T> extends UIContainer<T> {
    /** Optional identifier for the horizontal container. */
    id?: string;

    constructor(options?: UIHorizontalContainerOptions<T>);
}

/** Node widget representing an ImNodes node. */
declare interface UINodeOptions {
    /** Numeric identifier for the ImNodes node (required). */
    id: number;
    /** Optional title text shown in the node title bar. */
    title?: string;
    /** Optional children to populate the node. */
    children?: UIWidget[];
    /** Callback invoked when the node is closed. */
    onClose?: () => void;
    /** If true, the node will not show a close button and is always treated as open. */
    alwaysOpen?: boolean;
}

declare class UINode extends UIContainer {
    /** Numeric identifier used by ImNodes. */
    id: number;
    /** Node title displayed in the title bar (empty string when none). */
    title: string;
    /** Callback invoked when the node is closed. */
    onClose?: () => void;
    /** If true, the node will not show a close button and is always treated as open. */
    alwaysOpen: boolean;

    constructor(options: UINodeOptions);

    /** Engine-invoked render hook which emits ImNodes Begin/End node calls. */
    render(): void;

    /**
     * Engine-managed position of this node in ImNodes grid space.
     * Assigning to this property requests the engine to apply the position
     * before the node is begun on the next render call.
     */
    position: Vec2;
}

/** Attribute IO type for UIAttribute. */
declare enum UIAttributeIOType {
    Input,
    Output,
    Static
}

/** Options for creating a UIAttribute (ImNodes attribute/pin). */
declare interface UIAttributeOptions {
    /** Numeric identifier for the attribute (required). */
    id: number;
    /** Optional title text for the attribute. */
    title?: string;
    /** Input or Output attribute type. */
    ioType?: UIAttributeIOType;
    /** Optional children to populate the attribute. */
    children?: UIWidget[];
    /** Optional pin color override */
    pinColor?: Vec4;
    /** Optional pin shape override */
    pinShape?: UIPinShape;
}

/** Attribute widget representing an ImNodes attribute (pin). */
declare class UIAttribute extends UIContainer {
    /** Numeric identifier used by ImNodes for this attribute. */
    id: number;
    /** Optional title text for the attribute. */
    title: string;
    /** Attribute IO type (Input or Output). */
    ioType: UIAttributeIOType;
    /** Pin color override */
    pinColor?: Vec4;
    /** Pin shape override */
    pinShape?: UIPinShape;

    constructor(options: UIAttributeOptions);

    /** Engine-invoked render hook which begins and ends the attribute. */
    render(): void;
}

/** Node editor container backed by ImNodes. Accepts optional children. */
declare interface UINodeEditorOptions {
    id: string;
    /** Optional child widgets to populate the node editor. */
    children?: UIWidget[];
    /** Optional callback invoked when the user creates a link between attributes. */
    onLinkCreated?: (startAttr: number, endAttr: number) => void;
    /** Optional callback invoked when the user deletes a link. */
    onLinkDestroyed?: (linkIndex: number) => void;
    /** Optional callback invoked when the user starts dragging a link. */
    onLinkStarted?: (linkIndex: number) => void;
    /** Optional array of links to create when rendering. Each element is a tuple [startAttr, endAttr]. */
    links?: [number, number][];
    /** Optional context menu */
    contextMenu?: UIMenu;
    /** Color for new links */
    newLinkColor?: Vec4;
}

declare class UINodeEditor extends UIContainer {
    /** Construct a UINodeEditor with optional children. */
    constructor(options?: UINodeEditorOptions);

    /** Optional callback invoked when the user creates a link between attributes. */
    onLinkCreated?: (startAttr: number, endAttr: number) => void;
    /** Optional callback invoked when the user deletes a link. */
    onLinkDestroyed?: (linkIndex: number) => void;
    /** Optional callback invoked when the user starts dragging a link. */
    onLinkStarted?: (linkIndex: number) => void;

    /** Array of links currently shown in the editor. Each element is a tuple [startAttr, endAttr]. */
    links: ([number, number] | [number, number, Vec4])[];

    /** Engine-invoked render hook which wraps ImNodes Begin/End node editor. */
    render(): void;

    /** Context menu **/
    contextMenu?: UIMenu;

    /** Last right-click position in editor-local coordinates (read-only) */
    readonly lastRightClickPosition: Vec2;

    /** Color for new links */
    newLinkColor?: Vec4;

    id: string;
}

// === Menu and Popup widgets ===

/** Options for constructing a UIMenu. */
declare interface UIMenuOptions {
    id: UIID;
    /** Optional label shown for the menu. */
    label?: string;
    /** Optional children to populate the menu. */
    children?: UIWidget[];
}

/** Menu widget (ImGui::BeginMenu wrapper). */
declare class UIMenu extends UIContainer {
    /** Menu label shown in the menu bar or parent menu. */
    label: string;

    id: UIID;

    constructor(options?: UIMenuOptions);

    /** Engine-invoked render hook which will render the menu and its children. */
    render(): void;
}

declare interface UIMenuBarOptions {
    /** Optional children to populate the menubar. */
    children?: UIWidget[];
    mainMenu?: boolean;
}

/** Menubar widget (ImGui::BeginMenuBar wrapper). */
declare class UIMenuBar extends UIContainer {
    constructor(options?: UIMenuBarOptions);

    mainMenu: boolean;

    /** Engine-invoked render hook which will render the menu and its children. */
    render(): void;
}

/** Options for constructing a UIPopup. */
declare interface UIPopupOptions {
    /** Optional UIID identifying the popup. */
    id?: UIID;
    /** Optional children to populate the popup. */
    children?: UIWidget[];
    /** Modal popup */
    modal?: boolean;
    /** Modal title */
    title?: string;
}

/** Popup widget (ImGui popup wrapper). */
declare class UIPopup extends UIContainer {
    /** Optional UIID used to identify/open the popup. */
    id?: UIID | null;

    /** Whether the popup is open. Setting this to true will open the popup. */
    open: boolean;

    /** If true, the popup is modal. */
    modal: boolean;

    /** Modal title */
    title: string;

    constructor(options?: UIPopupOptions);

    /** Engine-invoked render hook that begins/ends the popup and renders children. */
    render(): void;
}

// UIMenuItem: a menu entry that triggers a callback when selected
declare interface UIMenuItemOptions {
    /** Menu item label shown in the menu. */
    label: string;
    /** Optional click callback invoked when the item is selected. */
    onClick?: () => void;
}

declare class UIMenuItem extends UIWidget {
    /** Text label of the menu item. */
    label: string;
    /** Optional callback invoked when the menu item is selected. */
    onClick?: () => void;

    /** Construct a UIMenuItem with required options. */
    constructor(options: UIMenuItemOptions);

    /** Engine-invoked render hook which calls ImGui::MenuItem. */
    render(): void;
}

declare enum UIPinShape {
    Circle,
    CircleFilled,
    Triangle,
    TriangleFilled,
    Quad,
    QuadFilled
}