import {Subeditor} from "../Subeditor";
import {Material} from "../../../assets/Material";
import {AssetID} from "../../../assets/AssetID";
import {World} from "../../../world/World";
import {ViewportTool} from "../tools/ViewportTool";
import {InspectorTool} from "../tools/InspectorTool";
import {StaticMeshComponent} from "../../../components/StaticMesh";
import {StaticMesh as StaticMeshActor} from "../../../actors/StaticMesh";
import {StaticMesh, Texture} from "../../../assets";
import {SphereGeometry} from "../../../geometry/SphereGeometry";
import {BoxGeometry} from "../../../geometry/BoxGeometry";
import {TorusGeometry} from "../../../geometry/TorusGeometry";
import {PlaneGeometry} from "../../../geometry/PlaneGeometry";
import {TransformComponent} from "../../../components/Transform";
import {Environment} from "../../../actors/Environment";
import {EnvironmentComponent} from "../../../components/Environment";
import {MaterialNodeGraphTool} from "./tools/MaterialNodeGraphTool";
import {MaterialGraph} from "./node-graph/MaterialGraph";
import {MaterialOutputNode} from "./node-graph/nodes/MaterialOutputNode";
import {MaterialConstantNode} from "./node-graph/nodes/MaterialConstantNode";
import {vec3} from "./node-graph/types";
import './node-graph/nodes/init';
import {Compiler, type ShaderParameter} from "./node-graph/compiler/Compiler";
import {Serializer} from "./Serializer";
import {game} from "../../../main";
import type {MaterialAttribute} from "./node-graph/MaterialAttribute";
import type {AssetRecord} from "../../../library/Library";
import {debounced, path as pathUtils} from "../../../utils";

export interface MaterialEditorOptions {
    asset: Material;
}

export enum PreviewMeshType {
    Sphere = 'Sphere',
    Box = 'Box',
    Torus = 'Torus',
    Plane = 'Plane'
}

export class MaterialEditor extends Subeditor<Material> {
    world: World = new World();
    viewportTools: ViewportTool<MaterialEditor>[] = [];
    inspectorTool: InspectorTool<Material>;
    nodeGraphTool: MaterialNodeGraphTool;
    toolbar: UIToolbar;
    graph: MaterialGraph;
    outputNode: MaterialOutputNode;

    previewActor?: StaticMeshActor;
    previewMeshType: PreviewMeshType = PreviewMeshType.Sphere;

    parameters: Map<MaterialAttribute, ShaderParameter> = new Map();

    constructor(options: MaterialEditorOptions) {
        super({...options, title: `Material Editor - ${options.asset.name}`});

        this.graph = new MaterialGraph({
            id: 'graph_' + this.asset.id.toString(),
            onAttributeChange: (attr) => {
                this.handleAttributeChange(attr);
            },
            onLinkCreated: (attr) => {
                this.handleGraphChange();
            },
            onLinkDestroyed: (attr) => {
                this.handleGraphChange();
            },
            onLinkStarted: (attr) => {

            }
        });

        this.graph.addNode(this.outputNode = new MaterialOutputNode({
            name: 'Output',
            graph: this.graph,
            alwaysOpen: true
        }));

        this.graph.addNode(new MaterialConstantNode({
            name: 'Vec3',
            graph: this.graph,
            constantType: vec3()
        }));

        this.inspectorTool = new InspectorTool<Material>({
            title: 'Inspector',
            instance: 0,
            subeditor: this,
            heading: 'Material Properties'
        });

        this.viewportTools.push(new ViewportTool({
            title: 'Viewport',
            instance: 0,
            subeditor: this,
            world: this.world
        }));

        const transform = this.viewportTools[0]!.cameraTransform;

        transform.position.set(-3, 0, -3);
        transform.lookAt(Vec3.ZERO);

        // Material node graph tool (node editor for material graphs)
        this.nodeGraphTool = new MaterialNodeGraphTool({
            title: 'Node Graph',
            instance: 0,
            subeditor: this
        });

        this.tools = [...this.viewportTools, this.inspectorTool, this.nodeGraphTool];

        this.toolbar = new UIToolbar({
            children: [
                new UIButton({
                    id: 'Build',
                    label: UIIcon.Build,
                    onClick: () => {
                        this.compileShader();
                    }
                }),
                new UISelectField<PreviewMeshType>({
                    id: 'PreviewMesh',
                    options: [
                        [PreviewMeshType.Sphere, 'Sphere'],
                        [PreviewMeshType.Box, 'Box'],
                        [PreviewMeshType.Torus, 'Torus'],
                        [PreviewMeshType.Plane, 'Plane']
                    ],
                    value: () => this.previewMeshType,
                    width: 140,
                    onChange: (value) => {
                        this.setPreviewMesh(value);
                    }
                })
            ]
        });

        this.rootWindow.children.push(this.toolbar);

        this.rootWindow.menuBar = new UIMenuBar({
            children: [
                new UIMenu({
                    id: new UIID('file'),
                    label: 'File',
                    children: [
                        new UIMenuItem({
                            label: 'Save',
                            onClick: async () => {
                                await this.saveAsset();
                            }
                        }),
                        new UIMenuItem({
                            label: 'Save As...',
                            onClick: async () => {
                                await this.saveAssetAs();
                            }
                        })
                    ]
                })
            ]
        });
    }

    async initialize() {
        // initialize viewport tools
        for (const tool of this.viewportTools) {
            await tool.initialize();
        }

        const world = this.world;

        // create a lightweight environment actor (no cubemap generation here)
        async function makeEnvironment() {
            const hdri = await Texture.createFromFile({
                name: 'EnvironmentEquirectangular',
                id: new AssetID(),
                // path: 'assets/hdri/kloofendal_48d_partly_cloudy_puresky_2k.exr',
                path: 'assets/hdri/DaySkyHDRI026A_2K_HDR.exr',
                // path: 'assets/testmap2.jpg',
                format: ImageFormat.eR32G32B32A32Sfloat
                // format: ImageFormat.eR8G8B8A8Unorm
            })

            const envActor = world.createActor(Environment, 'Environment');
            const ec = envActor.getComponent(EnvironmentComponent)!;

            ec.setFromEquirectangularTexture(hdri);

            return envActor;
        }

        // Create preview mesh actor and environment
        this.previewActor = world.createActor(StaticMeshActor, 'PreviewMesh');
        this.previewActor.getComponent(TransformComponent)?.position.set(0, 0, 0);

        this.setPreviewMesh(this.previewMeshType);

        await makeEnvironment();

        this.inspectorTool.setCustom(this.createInspectorTree(), "Material Properties");
    }

    private buildPreviewStaticMesh(type: PreviewMeshType, material: Material): StaticMesh {
        switch (type) {
            case PreviewMeshType.Sphere: {
                const sphere = new SphereGeometry({
                    radius: 1.5,
                    widthSegments: 64,
                    heightSegments: 32,
                    material
                });

                return StaticMesh.fromGeometry({
                    id: new AssetID(),
                    name: 'PreviewSphere',
                    geometry: sphere
                });
            }
            case PreviewMeshType.Box: {
                const box = new BoxGeometry({
                    width: 3,
                    height: 3,
                    depth: 3,
                    material
                });

                return StaticMesh.fromGeometry({
                    id: new AssetID(),
                    name: 'PreviewBox',
                    geometry: box
                });
            }
            case PreviewMeshType.Torus: {
                const torus = new TorusGeometry({
                    majorRadius: 1.2,
                    minorRadius: 0.45,
                    radialSegments: 48,
                    tubularSegments: 24,
                    arcLength: Math.PI * 2,
                    material
                });

                return StaticMesh.fromGeometry({
                    id: new AssetID(),
                    name: 'PreviewTorus',
                    geometry: torus
                });
            }
            case PreviewMeshType.Plane: {
                const plane = new PlaneGeometry({
                    width: 5,
                    depth: 5,
                    segmentsX: 1,
                    segmentsZ: 1,
                    material
                });

                return StaticMesh.fromGeometry({
                    id: new AssetID(),
                    name: 'PreviewPlane',
                    geometry: plane
                });
            }
        }
    }

    setPreviewMesh(type: PreviewMeshType) {
        this.previewMeshType = type;

        if (!this.previewActor) {
            return;
        }

        const smc = this.previewActor.getComponent(StaticMeshComponent)!;
        smc.staticMesh = this.buildPreviewStaticMesh(type, this.asset);
        smc.staticMesh.setMaterial(0, this.asset);
    }

    onRender() {
        super.onRender();
    }

    onUpdate(deltaTime: number): void {
        this.world.update(deltaTime);
    }

    async compileShader() {
        console.log('Compiling shader from material graph...');
        try {
            const compiler = new Compiler();
            const shaderModule = await compiler.compile(this.outputNode);

            const material = new Material({
                name: this.asset.name,
                id: this.asset.id,
                fragmentShader: shaderModule,
                uniformsSchema: compiler.getUniformSchema(),
                textureUniforms: compiler.getTextureUniforms()
            });

            console.log(compiler.getSource());

            await material.initialize();

            this.previewActor?.getComponent(StaticMeshComponent)!.staticMesh!.setMaterial(0, material);
            this.asset = material;

            this.parameters = compiler.parameters;

            this.inspectorTool.setCustom(this.createInspectorTree(), "Material Properties");
        } catch (e) {
            console.error(`Error compiling shader: ${e?.toString()}`);
            const material = new Material({id: this.asset.id, name: this.asset.name});
            await material.initialize();
            this.previewActor?.getComponent(StaticMeshComponent)!.staticMesh!.setMaterial(0, material);
        }
    }

    async updateUniforms() {
        const promises = [];
        for (const [attribute, parameter] of this.parameters.entries()) {
            const value = attribute.value.data;
            if (parameter.isTexture) {
                promises.push(this.asset.setTexture(parameter.mangled, value));
            } else {
                this.asset.setUniform(parameter.mangled, value);
            }
        }

        await Promise.all(promises);

    }

    private async saveAsset() {
        if (this.asset && !this.asset.id.isNull()) {
            await this.compileShader();

            const serializer = new Serializer();
            const data = serializer.serializeMaterial(this);
            const dataStr = JSON.stringify(data, null, 2);

            await fs.writeText(game.library.getAssetPath(this.asset.id), dataStr);
        } else {
            return this.saveAssetAs();
        }
    }

    private async saveAssetAs() {
        await this.compileShader();

        let initialPath;

        if (this.asset && !this.asset.id.isNull()) {
            initialPath = game.library.resolveAssetPath(game.library.getAssetRecordById(this.asset.id)!);
        } else {
            initialPath = game.library.rootPath;
        }

        const path = app.window.saveFileDialog(initialPath, [{
            name: 'Materials',
            extensions: 'hmat'
        }]);

        if (path === null) {
            return;
        }

        const libraryPath = fs.pathRelativeTo(path, game.library.rootPath);

        const copy = this.asset.clone();
        copy.id = new AssetID();
        copy.name = pathUtils.basename(path);

        if (fs.fileExists(path)) {
            const existingRecord = game.library.getAssetRecord(libraryPath);

            if (existingRecord) {
                copy.id = existingRecord.id;
            }
        }

        const serializer = new Serializer();
        const data = serializer.serializeMaterial(this);
        const dataStr = JSON.stringify(data, null, 2);

        await fs.writeText(path, dataStr);

        const record: AssetRecord = {
            id: copy.id,
            path: libraryPath,
            type: Material,
            depends: this.asset.textures.map(tex => tex?.texture.id).filter(id => id && !id.isNull()) as AssetID[]
        };

        game.library.registerAsset(record);

        this.asset = copy;

        this.updateWindowState(`Material Editor - ${this.asset.name}`);
    }

    private createInspectorTree() {
        const tree = new UIPropertyList({
            id: new UIID('MaterialInspectorTree'),
            heading: 'Material Properties',
            expanded: true
        });

        for (const parameter of this.parameters.values()) {
            tree.children.push(new UIPropertyItem({
                id: new UIID(`param_${parameter.mangled}`),
                label: parameter.name,
                children: [
                    parameter.attribute.fieldWidget!
                ]
            }));

        }

        return tree;
    }

    @debounced(30)
    handleAttributeChange(attribute: MaterialAttribute) {
        if (attribute.isParameterized) {
            // If this is a parameter, we can update the uniform value
            // instead of recompiling the entire shader
            this.updateUniforms();
        } else {
            // If this is not a parameter, we need to recompile the shader
            this.compileShader();
        }
    }

    @debounced(30)
    handleGraphChange() {
        this.compileShader();
    }
}

export async function materialEditorLoader(id: AssetID): Promise<MaterialEditor> {
    const editor = new MaterialEditor({
        asset: (await game.library.loadAsset(Material, id)).asset!
    });

    await editor.initialize();

    const data = JSON.parse(await fs.readText(game.library.getAssetPath(id)));

    const serializer = new Serializer();
    await serializer.deserializeMaterial(editor, data);

    try {
        await editor.compileShader();
    } catch (e) {
        console.error(`Error compiling shader on load: ${e?.toString()}`);
    }

    return editor;
}

export async function materialEditorCreator(): Promise<MaterialEditor> {
    const newMaterial = new Material({
        name: 'NewMaterial',
        id: AssetID.Null
    });

    await newMaterial.initialize();

    const editor = new MaterialEditor({
        asset: newMaterial
    });

    await editor.initialize();

    return editor;
}