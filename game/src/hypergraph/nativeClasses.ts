import {Hypergraph} from "./Hypergraph";
import {Class} from "../assets";
import {anyType} from "./types";
import {arrayAssetId, objectAssetId} from "./nativeClassIds";

export function registerNativeClasses() {
    Hypergraph.registerClass({
        id: objectAssetId,
        name: 'Object',
        description: 'Base class for all objects in the hypergraph system.'
    })(async (library) => new Class({
        id: objectAssetId,
        name: 'Object',
        script: {
            nativeClass: Object
        },
    }));

    Hypergraph.registerClass({
        id: arrayAssetId,
        name: 'Array',
        description: 'A collection of values.'
    })(async (library) => new Class({
            id: arrayAssetId,
            name: 'Array',
            script: {
                nativeClass: Array
            },
            parent: await library.loadAsset(Class, objectAssetId),
            templateArgs: [{
                name: 'T',
                extendsType: anyType()
            }]
        })
    );
}