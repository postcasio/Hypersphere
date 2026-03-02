import "core-js"
import {Game} from "./Game";
import {Editor} from "./editor/Editor";
import './editor/subeditors';

export const game = new Game();

game.start(async () => {
    await game.addLayer(game.editor = new Editor());
});
