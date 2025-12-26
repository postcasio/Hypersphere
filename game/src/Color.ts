export class Color extends Vec4 {
    static readonly WHITE = new Color(1, 1, 1, 1);
    static readonly BLACK = new Color(0, 0, 0, 1);
    static readonly RED = new Color(1, 0, 0, 1);
    static readonly GREEN = new Color(0, 1, 0, 1);
    static readonly BLUE = new Color(0, 0, 1, 1);
    static readonly YELLOW = new Color(1, 1, 0, 1);
    static readonly MAGENTA = new Color(1, 0, 1, 1);
    static readonly CYAN = new Color(0, 1, 1, 1);
    static readonly ORANGE = new Color(1, 0.5, 0, 1);
    static readonly PURPLE = new Color(0.5, 0, 0.5, 1);
    static readonly PINK = new Color(1, 0.75, 0.8, 1);
    static readonly BROWN = new Color(0.65, 0.16, 0.16, 1);

    static readonly TRANSPARENT = new Color(0, 0, 0, 0);

    static readonly UI_ACCENT_COLOR = new Color(0, 0.7, 1.0, 1.0);
    static readonly UI_GRAY_DARKEST = new Color(0.11, 0.11, 0.11, 1.0);
    static readonly UI_GRAY_DARKER = new Color(0.17, 0.17, 0.17, 1.0);
    static readonly UI_GRAY_DARK = new Color(0.3, 0.3, 0.3, 1.0);
    static readonly UI_GRAY_MEDIUM = new Color(0.4, 0.4, 0.4, 1.0);
    static readonly UI_GRAY_LIGHT = new Color(0.5, 0.5, 0.5, 1.0);

    mix(other: Color, factor: number): Color {
        const r = this.x * (1 - factor) + other.x * factor;
        const g = this.y * (1 - factor) + other.y * factor;
        const b = this.z * (1 - factor) + other.z * factor;
        const a = this.w * (1 - factor) + other.w * factor;
        return new Color(r, g, b, a);
    }

    toHex(): string {
        const r = Math.round(this.x * 255);
        const g = Math.round(this.y * 255);
        const b = Math.round(this.z * 255);
        const a = Math.round(this.w * 255);
        return (
            '#' +
            r.toString(16).padStart(2, '0') +
            g.toString(16).padStart(2, '0') +
            b.toString(16).padStart(2, '0') +
            a.toString(16).padStart(2, '0')
        );
    }

    static fromHex(hex: string): Color {
        if (hex.startsWith('#')) {
            hex = hex.slice(1);
        }
        if (hex.length !== 8) {
            throw new Error('Hex color must be 8 characters long (RRGGBBAA)');
        }
        const r = parseInt(hex.slice(0, 2), 16) / 255;
        const g = parseInt(hex.slice(2, 4), 16) / 255;
        const b = parseInt(hex.slice(4, 6), 16) / 255;
        const a = parseInt(hex.slice(6, 8), 16) / 255;
        return new Color(r, g, b, a);
    }
}