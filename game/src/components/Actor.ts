import {Component} from "./Component";
import {Actor} from "../actors/Actor";
import {
    EDITOR_PROPERTIES_FOR, type EditorProperties,
    instanceOf
} from "../editor/editor-properties";

export class ActorComponent<T extends Actor> extends Component {
    actor?: T;

    dispose(): void {

    }

    static [EDITOR_PROPERTIES_FOR('ActorComponent')](obj: ActorComponent<Actor>): EditorProperties<ActorComponent<Actor>> {
        return {
            name: 'Actor',
            properties: [
                { name: 'Actor', key: 'actor', type: instanceOf(Actor)}
            ],
            createFieldWidget(obj: ActorComponent<Actor>, list: UIPropertyList): UIWidget {
                return new UIText({
                    text: obj.actor?.constructor.name || '(None)'
                });
            }
        }
    }
}