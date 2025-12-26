import {type AssetThumbnailGenerator, ThumbnailManager} from "../ThumbnailManager";
import {AssetID, Texture} from "../../../assets";

@ThumbnailManager.generator(Texture)
export class TextureThumbnailGenerator implements AssetThumbnailGenerator<Texture> {
    async generate(asset: Texture, targetSize: IVec2): Promise<Texture> {
        // Adjust the target size to maintain aspect ratio
        const imageAspectRatio = asset.image.extent.x / asset.image.extent.y;

        const thumbnailSize = new UVec2(targetSize);

        if (imageAspectRatio > 1) {
            thumbnailSize.y = thumbnailSize.x / imageAspectRatio;
        } else {
            thumbnailSize.x = thumbnailSize.y * imageAspectRatio;
        }

        const thumbnailTexture = new Texture({
            id: AssetID.Null,
            name: `Thumbnail_${asset.id.toString()}`,
            extent: thumbnailSize,
            format: ImageFormat.eR8G8B8A8Srgb
        });

        const commandBuffer = new CommandBuffer();
        commandBuffer.begin(CommandBufferUsageFlags.eOneTimeSubmit);
        commandBuffer.pipelineBarrier({
            image: thumbnailTexture.image,
            newLayout: ImageLayout.eTransferDstOptimal
        });
        commandBuffer.pipelineBarrier({
            image: asset.image,
            newLayout: ImageLayout.eTransferSrcOptimal
        });
        commandBuffer.blitImage({
            sourceImage: asset.image,
            destinationImage: thumbnailTexture.image,
            sourceExtent: new IVec3(asset.image.extent),
            destinationExtent: new IVec3(thumbnailTexture.image.extent)
        });
        commandBuffer.pipelineBarrier({
            image: thumbnailTexture.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal
        });
        commandBuffer.pipelineBarrier({
            image: asset.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal
        });
        commandBuffer.end();
        app.renderContext.submitImmediateCommands(commandBuffer);

        return thumbnailTexture;
    }
}
