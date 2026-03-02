import {Component} from "./Component";
import {AssetID, Texture, TextureType} from "../assets";
import {EquirectangularToCubemapRenderer} from "../render/EquirectangularToCubemapRenderer";
import {IrradianceRenderer} from "../render/IrradianceRenderer";
import {PrefilteredEnvironmentRenderer} from "../render/PrefilteredEnvironmentRenderer";
import type {BindlessTexture} from "../render/BindlessTextureSet";
import {game} from "../main";
import {buildPropertyListFromObject, EDITOR_PROPERTIES_FOR, type EditorProperties} from "../editor/editor-properties";
import {UITextureField} from "../editor/ui/UITextureField";

export class EnvironmentComponent extends Component {
    environmentMap?: BindlessTexture;
    irradianceMap?: BindlessTexture;
    prefilteredEnvironmentMap?: BindlessTexture;

    dispose(): void {
        this.environmentMap?.dispose();
        this.irradianceMap?.dispose();
        this.prefilteredEnvironmentMap?.dispose();
    }

    async setFromEquirectangularTexture(envTexture: Texture): Promise<void> {
        const commandBuffer = new CommandBuffer();
        const bindlessSet = game.renderContext.globalCubeSamplers;

        this.environmentMap = bindlessSet.replaceTexture(this.environmentMap, new Texture({
            name: 'EnvironmentCubemap',
            id: AssetID.Null,
            extent: new UVec2(512, 512),
            format: ImageFormat.eR16G16B16A16Sfloat,
            type: TextureType.TextureCube,
            mipLevels: 1
        }).createRef());

        this.irradianceMap = bindlessSet.replaceTexture(this.irradianceMap, new Texture({
            name: 'EnvironmentIrradianceCubemap',
            id: AssetID.Null,
            extent: new UVec2(32, 32),
            format: ImageFormat.eR16G16B16A16Sfloat,
            type: TextureType.TextureCube
        }).createRef());

        this.prefilteredEnvironmentMap = bindlessSet.replaceTexture(this.prefilteredEnvironmentMap, new Texture({
            name: 'PrefilteredEnvironmentCubemap',
            id: AssetID.Null,
            extent: new UVec2(128, 128),
            format: ImageFormat.eR16G16B16A16Sfloat,
            type: TextureType.TextureCube,
            mipLevels: 5
        }).createRef());

        const envRenderer = new EquirectangularToCubemapRenderer();
        await envRenderer.initialize({format: ImageFormat.eR16G16B16A16Sfloat});

        commandBuffer.begin(CommandBufferUsageFlags.eOneTimeSubmit);

        envRenderer.run({
            equirectangularTexture: envTexture,
            cubemapTexture: this.environmentMap.texture.asset!,
            commandBuffer
        })

        const irradianceRenderer = new IrradianceRenderer();
        await irradianceRenderer.initialize({format: ImageFormat.eR16G16B16A16Sfloat});

        irradianceRenderer.run({
            inputCubemap: this.environmentMap.texture.asset!,
            targetCubemap: this.irradianceMap.texture.asset!,
            commandBuffer
        });

        const pfRenderer = new PrefilteredEnvironmentRenderer();
        await pfRenderer.initialize({format: ImageFormat.eR16G16B16A16Sfloat});

        pfRenderer.run({
            commandBuffer,
            inputCubemap: this.environmentMap.texture.asset!,
            targetCubemap: this.prefilteredEnvironmentMap.texture.asset!
        });

        commandBuffer.end();
        app.renderContext.submitImmediateCommands(commandBuffer);
    }

    static [EDITOR_PROPERTIES_FOR('EnvironmentComponent')](obj: EnvironmentComponent): EditorProperties<EnvironmentComponent> {
        return {
            name: 'Environment',
            createUI(obj: EnvironmentComponent, heading: string, onChange) {
                const list = buildPropertyListFromObject({
                    object: obj,
                    id: 'EnvironmentComponent',
                    heading: heading,
                    skipCreateUI: true
                });

                // Equirectangular input - choosing a 2D texture will trigger cubemap generation
                const eqItem = new UIPropertyItem({
                    id: new UIID('EnvironmentComponent.Equirectangular'),
                    label: 'Equirectangular Texture'
                });

                eqItem.children.push(new UITextureField({
                    id: 'EnvironmentComponent.Equirectangular.Field',
                    value: () => AssetID.Null,
                    textureType: TextureType.Texture2D,
                    width: 220,
                    onChange: async (assetId: AssetID) => {
                        if (!assetId || assetId.equals(AssetID.Null)) return;

                        const texRef = await game.library.loadAsset(Texture, assetId);
                        if (!texRef.asset) return;

                        console.log(`Generating cubemaps from equirectangular texture ${texRef.asset.name} (${texRef.asset.id})`);
                        // Generate cubemaps from the chosen equirectangular texture
                        try {
                            await obj.setFromEquirectangularTexture(texRef.asset);
                        } catch (e) {
                            console.error('Failed to generate cubemaps from equirectangular texture:', e);
                        }

                        console.log(`Generated environment map: ${obj.environmentMap?.texture.asset?.name} (${obj.environmentMap?.texture.asset?.id})`);

                        onChange?.(obj);
                    }
                }));

                list.children.push(eqItem);

                // Display fields for the generated cubemaps (read-only asset id if available)
                const envItem = new UIPropertyItem({
                    id: new UIID('EnvironmentComponent.EnvironmentMap'),
                    label: 'Environment Map'
                });

                envItem.children.push(new UITextureField({
                    id: 'EnvironmentComponent.EnvironmentMap.Field',
                    value: () => obj.environmentMap?.texture.id ?? AssetID.Null,
                    textureType: TextureType.TextureCube,
                    width: 220,
                    onChange: (_id: AssetID) => {
                        // Bindless textures aren't backed by library assets; ignore manual changes here.
                    }
                }));

                list.children.push(envItem);

                const irrItem = new UIPropertyItem({
                    id: new UIID('EnvironmentComponent.IrradianceMap'),
                    label: 'Irradiance Map'
                });

                irrItem.children.push(new UITextureField({
                    id: 'EnvironmentComponent.IrradianceMap.Field',
                    value: () => obj.irradianceMap?.texture.id ?? AssetID.Null,
                    textureType: TextureType.TextureCube,
                    width: 220,
                    onChange: (_id: AssetID) => {}
                }));

                list.children.push(irrItem);

                const pfItem = new UIPropertyItem({
                    id: new UIID('EnvironmentComponent.PrefilteredMap'),
                    label: 'Prefiltered Environment Map'
                });

                pfItem.children.push(new UITextureField({
                    id: 'EnvironmentComponent.PrefilteredMap.Field',
                    value: () => obj.prefilteredEnvironmentMap?.texture.id ?? AssetID.Null,
                    textureType: TextureType.TextureCube,
                    width: 220,
                    onChange: (_id: AssetID) => {}
                }));

                list.children.push(pfItem);

                return list;
            }
        };
    }
}