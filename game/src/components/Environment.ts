import {Component} from "./Component";
import {AssetID, Texture, TextureType} from "../assets";
import {EquirectangularToCubemapRenderer} from "../render/EquirectangularToCubemapRenderer";
import {IrradianceRenderer} from "../render/IrradianceRenderer";
import {PrefilteredEnvironmentRenderer} from "../render/PrefilteredEnvironmentRenderer";
import type {BindlessTexture} from "../render/BindlessTextureSet";
import {game} from "../main";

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
}