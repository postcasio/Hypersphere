import {type AssetThumbnailGenerator, ThumbnailManager} from "../ThumbnailManager";
import {AssetID, Material, StaticMesh, Texture, TextureType} from "../../../assets";
import {SceneRenderer} from "../../../render/SceneRenderer";
import {World} from "../../../world/World";
import {Camera} from "../../../world/Camera";
import {TransformComponent} from "../../../components/Transform";
import {StaticMeshComponent} from "../../../components/StaticMesh";
import {SphereGeometry} from "../../../geometry/SphereGeometry";
import {EnvironmentComponent} from "../../../components/Environment";

@ThumbnailManager.generator(Material)
export class MaterialThumbnailGenerator implements AssetThumbnailGenerator<Material> {
    async generate(asset: Material, targetSize: IVec2): Promise<Texture> {
        const sceneRenderer = new SceneRenderer();

        await sceneRenderer.initialize({
            extent: new UVec2(targetSize),
            format: ImageFormat.eR8G8B8A8Srgb,
            mipLevels: -1
        });

        await asset.initialize();

        // Create material instance for rendering
        const materialInstance = await asset.createInstance();

        const world = new World();

        const camera = new Camera();
        camera.setPerspectiveProjection(90, targetSize.x / targetSize.y, 0.1, 1000);
        const cameraTransform = new TransformComponent();
        cameraTransform.position = new Vec3(0, 0, 1.5);
        cameraTransform.lookAt(new Vec3(0, 0, 0));

        const sphere = world.createEntity();
        world.addComponent(sphere, new TransformComponent());
        world.addComponent(sphere, new StaticMeshComponent()).staticMesh = StaticMesh.fromGeometry({
            name: "ThumbnailSphere",
            id: AssetID.Null,
            geometry: (new SphereGeometry({radius: 1, materialInstance, heightSegments: 64, widthSegments: 64})),
        });

        const environment = world.createEntity();
        await (world.addComponent(environment, new EnvironmentComponent()).setFromEquirectangularTexture(await Texture.createFromFile({
            name: "ThumbnailEnvironment",
            id: AssetID.Null,
            path: "assets/hdri/DaySkyHDRI026A_2K_HDR.exr",
            format: ImageFormat.eR32G32B32A32Sfloat,
            type: TextureType.Texture2D
        })));

        const commandBuffer = new CommandBuffer();
        commandBuffer.begin(CommandBufferUsageFlags.eOneTimeSubmit);

        sceneRenderer.run({
            world,
            camera,
            cameraPosition: cameraTransform.position,
            cameraView: cameraTransform.getTransform().inverse(),
            commandBuffer,
            renderSettings: {
                useSsao: true,
                useHdr: true
            }
        });

        const texture = sceneRenderer.getOutput().asset!;

        commandBuffer.pipelineBarrier({
            image: texture.image,
            baseMipLevel: 1,
            mipLevelCount: texture.mipLevels - 1,
            newLayout: ImageLayout.eTransferDstOptimal
        });

        console.log(`Generating mipmaps for thumbnail texture: ${texture.name} (${texture.extent.x}x${texture.extent.y}, mipLevels: ${texture.mipLevels})`);

        texture.generateMipmaps(commandBuffer);

        commandBuffer.end();
        app.renderContext.submitImmediateCommands(commandBuffer);

        world.dispose();
        sceneRenderer.dispose();


        return texture;
    }
}
