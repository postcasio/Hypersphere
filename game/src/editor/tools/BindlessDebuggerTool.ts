import type {EditorToolOptions} from "../Tool";
import {EditorTool} from "../Tool";
import {game} from "../../main";
import type {BindlessTexture, BindlessTextureSet} from "../../render/BindlessTextureSet";
import {UITextureDebugger} from "../ui/UITextureDebugger";

export class BindlessDebuggerTool extends EditorTool {
    setSelect: UISelectField;
    indexSelect: UISelectField;
    // the preview widget — we'll use TextureDebugger when a texture is available
    view: UITextureDebugger | UITexture | UIText;
    // keep a reference to the UISection so we can swap the last child (the preview)
    section!: UISection;
    // separate preview section (right column)
    previewSection!: UISection;

    // which bindless set we're inspecting: 'globalSamplers' or 'globalCubeSamplers'
    private selectedSetKey: 'globalSamplers' | 'globalCubeSamplers' = 'globalSamplers';
    private selectedIndex: number = 0;

    constructor(options: EditorToolOptions) {
        super(options);

        // toolbar with a set selector and an index selector
        const toolbar = new UIToolbar();

        // Refresh button so the list is only updated when the user requests it
        toolbar.children.push(new UIButton({
            id: `${this.id}.Refresh`,
            label: 'Refresh',
            onClick: () => {
                this.updateIndexList();
            }
        }));

        this.setSelect = new UISelectField({
            id: `${this.id}.SetSelect`,
            options: ['Samplers', 'Cube Samplers'],
            selectedIndex: 0,
            onChangeIndex: () => {
                this.selectedSetKey = this.setSelect.selectedIndex === 1 ? 'globalCubeSamplers' : 'globalSamplers';
                this.selectedIndex = 0;
                this.updateIndexList();
                this.updatePreview();
            }
        });

        // moved this.setSelect out of the toolbar so the dropdown appears on its own line

        this.indexSelect = new UISelectField({
            id: `${this.id}.IndexSelect`,
            options: ['0: (empty)'],
            selectedIndex: 0,
            onChangeIndex: () => {
                this.selectedIndex = this.indexSelect.selectedIndex || 0;
                this.updatePreview();
            }
        });

        // moved this.indexSelect out of the toolbar so the dropdown appears on its own line

        // initial placeholder: a simple text node until a real texture is selected
        this.view = new UIText({text: '(no texture selected)'});

        // add toolbar first, then add the dropdowns as separate children so they stack vertically
        // We'll place the toolbar and selection controls in the left column, and the preview in the right column
        const leftSection = new UISection();
        this.section = leftSection;

        // label + set select (on its own line)
        leftSection.children.push(new UIText({text: 'Bindless Set:'}));
        leftSection.children.push(this.setSelect);

        // label + index select (on its own line)
        leftSection.children.push(new UIText({text: 'Index:'}));
        leftSection.children.push(this.indexSelect);

        this.window.children.push(toolbar);

        // right-hand preview section (initially contains the placeholder view)
        const previewSection = new UISection();
        this.previewSection = previewSection;
        previewSection.children.push(this.view);

        // Build a UITable with two columns: left (fixed width) and right (stretch)
        const table = new UITable({
            columns: [
                { heading: 'Selection', width: 260, flags: UITableColumnFlags.WidthFixed },
                { heading: 'Preview', width: 0, flags: UITableColumnFlags.WidthStretch }
            ]
        });

        // Create a single row and two cells, then attach the left and preview sections as their children.
        const row = new UIRow();
        const leftCell = new UICell();

        leftCell.children.push(leftSection);
        const rightCell = new UICell();
        rightCell.children.push(previewSection);
        row.children.push(leftCell);
        row.children.push(rightCell);

        // attach the row to the table, and push toolbar above the table
        table.children.push(row);
        this.window.children.push(table);

        // build initial list
        this.updateIndexList();
        this.updatePreview();
    }

    // read slots from the selected BindlessTextureSet and populate the index select field
    updateIndexList() {
        const rc = game.renderContext;
        const set = rc ? rc[this.selectedSetKey] : undefined;

        let options: UISelectOption<number>[];

        if (!set) {
            options = [[0, '(no render context)']];
        } else {
            const slots = set.slots;

            // if slots is empty, present a small range (0) so user can still select
            if ((slots.length === 0)) {
                options = [[0, '0: (empty)']];
            } else {
                options = slots.map((s: BindlessTexture | null, idx: number) => {
                    if (!s) return [idx, `${idx}: (empty)`];
                    const tex = s.texture.asset!;
                    const name = tex.name ? tex.name : (tex.id ? `Texture ${tex.id}` : `Slot ${idx}`);
                    return [idx, `${idx}: ${name}`];
                });
            }
        }

        // keep previous selection if possible
        const prev = this.selectedIndex;
        this.indexSelect.options = options;

        if (prev >= 0 && prev < options.length) {
            this.indexSelect.selectedIndex = prev;
            this.selectedIndex = prev;
        } else {
            this.indexSelect.selectedIndex = 0;
            this.selectedIndex = 0;
        }
    }

    updatePreview() {
        const rc = game.renderContext;
        if (!rc) {
            // no render context — ensure placeholder is shown
            if (!(this.view instanceof UIText)) {
                const placeholder = new UIText({text: '(no texture selected)'});
                // replace last child of preview section
                this.previewSection.children[this.previewSection.children.length - 1] = placeholder;
                this.view = placeholder;
            }
            return;
        }

        let textureSet: BindlessTextureSet;
        switch (this.selectedSetKey) {
            case 'globalSamplers':
            default:
                textureSet = rc.globalSamplers;
                break;
            case 'globalCubeSamplers':
                textureSet = rc.globalCubeSamplers;
                break;
        }
        const slots = textureSet.slots;
        const idx = this.selectedIndex || 0;
        const entry = slots[idx];

        if (entry && entry.texture) {
            const tex = entry.texture;

            // if we're not already showing a TextureDebugger for this texture, replace the preview
            if (!(this.view instanceof UITextureDebugger) || !this.view.texture.id.equals(tex.id)) {
                const dbg = new UITextureDebugger({id: `${this.id}.TextureDebugger`, texture: tex.asset!});
                // replace the last child of the preview section
                this.previewSection.children[this.previewSection.children.length - 1] = dbg;
                this.view = dbg;
            }
            return;

        }

        // no valid texture — replace preview with a simple placeholder if needed
        if (!(this.view instanceof UIText)) {
            const placeholder = new UIText({text: '(no texture selected)'});
            this.previewSection.children[this.previewSection.children.length - 1] = placeholder;
            this.view = placeholder;
        }
    }

    onRender() {
        // no per-frame refresh of the index list — user must click Refresh
        super.onRender();
    }
}
