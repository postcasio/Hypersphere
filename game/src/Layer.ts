import type {Game} from "./Game";

export interface Layer {
    onAttach(game: Game): void | Promise<void>;
    onDetach(game: Game): void | Promise<void>;
    onRender(): void;
    onUpdate(deltaTime: number): void;
    onSwapChainInvalidated(): void;
}