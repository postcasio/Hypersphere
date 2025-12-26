import type { Subeditor } from "./Subeditor";
import type {Asset} from "../../assets/Asset";

export type EditorLoader<T extends Asset> = (path: string) => Promise<Subeditor<T>>;