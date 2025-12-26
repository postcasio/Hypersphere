export class UIPropertyListNodeContainer extends UIContainer {
    constructor() {
        super();
    }

    render(depth: number) {
        for (const child of this.children) {
            child.render(depth);
        }
    }
}