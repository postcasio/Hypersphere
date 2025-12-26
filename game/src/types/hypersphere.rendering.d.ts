/** Rendering context and frame submission helpers. */
declare class RenderContext {
    /** Swapchain associated with the presentation surface. */
    readonly swapChain: SwapChain;
    readonly displayScale: Vec2;

    private constructor();

    /**
     * Retrieves the command buffer for the current frame.
     * @returns Command buffer for recording GPU commands.
     */
    getCurrentCommandBuffer(): CommandBuffer;

    /**
     * Gets the ImGui image used for rendering the UI.
     */
    getImGuiImage(): Image;

    /**
     * Renders the ImGui UI using the provided command buffer.
     *
     * This should be called after all other rendering commands for the frame.
     *
     * @param commandBuffer
     */
    renderImGui(commandBuffer: CommandBuffer): void;

    /**
     * Submits a one-shot command buffer immediately and waits for completion.
     * This is intended for short GPU tasks like texture uploads or one-off render operations.
     * @param commandBuffer CommandBuffer previously recorded and ended.
     */
    submitImmediateCommands(commandBuffer: CommandBuffer): void;
}

/** Swapchain for presenting images to the window. */
declare class SwapChain {
    /** Swapchain surface width in pixels. */
    readonly width: number;
    /** Swapchain surface height in pixels. */
    readonly height: number;
    /** Swapchain surface extent in pixels. */
    readonly extent: UVec2;
    /** Maximum number of images supported by the swapchain. */
    readonly maxImageCount: number;
    /** Actual number of images in the swapchain. */
    readonly imageCount: number;
    /** Index of the current image that will be presented. */
    readonly currentImageIndex: number;
    /** Pixel format of the swapchain images. */
    readonly format: ImageFormat;

    private constructor();

    /**
     * Gets an image by index.
     * @param index Image index in [0, imageCount).
     */
    getImage(index: number): Image;

    /**
     * Gets an image view by index.
     * @param index Image index in [0, imageCount).
     */
    getImageView(index: number): ImageView;

    /** Gets the current swapchain image. */
    getCurrentImage(): Image;

    /** Gets the current swapchain image view. */
    getCurrentImageView(): ImageView;

    /**
     * Registers a callback that is called when the swapchain is invalidated (e.g., due to window resize).
     * @param callback
     */
    onInvalidated(callback: () => void): void;
}

/** Options for constructing an Image resource. */
declare interface ImageOptions {
    /** Optional debug name. */
    name?: string;
    /** Image extent as [width, height, depth]. */
    extent?: UVec3;
    /** Number of mipmap levels. */
    mipLevels?: number;
    /** Number of array layers. */
    layers?: number;
    /** Image pixel format. (Required) */
    format: ImageFormat;
    /** Image dimensionality (1D/2D/3D). */
    type?: ImageType;
    /** Usage flags bitmask describing how the image will be used. */
    usage: ImageUsageFlags;
}

/** GPU image resource. */
declare class Image {
    /** Debug name. */
    readonly name: string;
    /** Image extent as [width, height, depth]. */
    readonly extent: UVec3;
    /** Number of mipmap levels. */
    readonly mipLevels: number;
    /** Number of array layers. */
    readonly layers: number;
    /** Image pixel format. */
    readonly format: ImageFormat;
    /** Image dimensionality (1D/2D/3D). */
    readonly type: ImageType;
    /** Usage flags bitmask. */
    readonly usage: ImageUsageFlags;

    /**
     * Creates an image resource.
     * @param options Image creation options.
     */
    constructor(options: ImageOptions);

    /**
     * Uploads pixel data into the image (replaces image contents for level 0 / all layers as appropriate).
     * @param data Source data (ArrayBuffer, TypedArray, or DataView).
     */
    upload(data: ArrayBufferLike | ArrayBufferView): void;

    /**
     * Records mipmap generation commands for this image into the given command buffer.
     *
     * Note: this only records commands; you are responsible for beginning/ending and submitting the command buffer.
     */
    generateMipmaps(commandBuffer: CommandBuffer): void;
}

/** Component swizzle overrides for an ImageView. */
declare interface ImageViewComponents {
    /** Red channel mapping. */
    r?: ComponentSwizzle;
    /** Green channel mapping. */
    g?: ComponentSwizzle;
    /** Blue channel mapping. */
    b?: ComponentSwizzle;
    /** Alpha channel mapping. */
    a?: ComponentSwizzle;
}

/** Options for constructing an ImageView. */
declare interface ImageViewOptions {
    /** Source image to view. (Required) */
    image: Image;
    /** Optional debug name. */
    name?: string;
    /** View type (2D, 3D, cube, etc.). */
    viewType?: ImageViewType;
    /** Base mip level to start the view from. */
    baseMipLevel?: number;
    /** Number of mip levels in the view. */
    mipLevels?: number;
    /** Base array layer to start the view from. */
    baseArrayLayer?: number;
    /** Number of array layers in the view. */
    arrayLayers?: number;
    /** Optional component swizzle mapping. */
    components?: ImageViewComponents;
    /** Image view creation flags (bitmask). */
    flags?: ImageViewCreateFlags;
}

/** Image view into an Image resource. */
declare class ImageView {
    /** Debug name. */
    readonly name: string;
    /** Pixel format of the underlying image. */
    readonly format: ImageFormat;
    /** Source image. */
    readonly image: Image;

    /**
     * Creates an image view.
     * @param options Image view options.
     */
    constructor(options: ImageViewOptions);
}

/** Options for constructing a Sampler. */
declare interface SamplerOptions {
    /** Optional debug name. */
    name?: string;
    /** Sampler creation flags. */
    flags?: number;
    /** Magnification filter. */
    magFilter?: Filter;
    /** Minification filter. */
    minFilter?: Filter;
    /** Mipmap sampling mode. */
    mipmapMode?: SamplerMipmapMode;
    /** U wrap mode. */
    addressModeU?: SamplerAddressMode;
    /** V wrap mode. */
    addressModeV?: SamplerAddressMode;
    /** W wrap mode. */
    addressModeW?: SamplerAddressMode;
    /** Mip LOD bias. */
    mipLodBias?: number;
    /** Enables anisotropic filtering. */
    anisotropyEnable?: boolean;
    /** Maximum anisotropy value. */
    maxAnisotropy?: number;
    /** Enables comparison sampling. */
    compareEnable?: boolean;
    /** Comparison operation for shadow/PCF sampling. */
    compareOp?: CompareOp;
    /** Minimum level-of-detail. */
    minLod?: number;
    /** Maximum level-of-detail. */
    maxLod?: number;
    /** Border color used for clamp-to-border modes. */
    borderColor?: BorderColor;
    /** Use unnormalized texture coordinates. */
    unnormalizedCoordinates?: boolean;
}

/** Texture sampler state object. */
declare class Sampler {
    /** Debug name. */
    readonly name: string;

    /**
     * Creates a sampler state object.
     * @param options Sampler creation options.
     */
    constructor(options: SamplerOptions);
}

/** Attachment description used when creating a RenderPass. */
declare interface AttachmentDescriptionInit {
    /** Pixel format of the attachment. (Required) */
    format: ImageFormat;
    /** Number of samples per pixel. */
    samples?: SampleCount;
    /** Load operation for the color/depth stencil content. */
    loadOp?: AttachmentLoadOp;
    /** Store operation for the color/depth stencil content. */
    storeOp?: AttachmentStoreOp;
    /** Load operation for the stencil aspect. */
    stencilLoadOp?: AttachmentLoadOp;
    /** Store operation for the stencil aspect. */
    stencilStoreOp?: AttachmentStoreOp;
    /** Initial image layout before the render pass begins. */
    initialLayout?: ImageLayout;
    /** Final image layout after the render pass ends. */
    finalLayout?: ImageLayout;
}

/** Fully resolved attachment description returned by the engine. */
declare interface AttachmentDescription {
    /** Pixel format of the attachment. */
    format: ImageFormat;
    /** Number of samples per pixel. */
    samples: SampleCount;
    /** Load operation for the color/depth stencil content. */
    loadOp: AttachmentLoadOp;
    /** Store operation for the color/depth stencil content. */
    storeOp: AttachmentStoreOp;
    /** Load operation for the stencil aspect. */
    stencilLoadOp: AttachmentLoadOp;
    /** Store operation for the stencil aspect. */
    stencilStoreOp: AttachmentStoreOp;
    /** Initial image layout before the render pass begins. */
    initialLayout: ImageLayout;
    /** Final image layout after the render pass ends. */
    finalLayout: ImageLayout;
}

/** Options for constructing a RenderPass. */
declare interface RenderPassOptions {
    /** Optional debug name. */
    name?: string;
    /** List of attachments used by the render pass. (Required) */
    attachments: AttachmentDescriptionInit[];
}

/** A collection of attachments and subpass compatibility used for rendering. */
declare class RenderPass {
    /** Debug name. */
    readonly name: string;
    /** Attachment descriptions. */
    readonly attachments: AttachmentDescription[];

    /**
     * Creates a render pass object.
     * @param options Render pass options.
     */
    constructor(options: RenderPassOptions);
}

/** Options for constructing a Framebuffer. */
declare interface FramebufferOptions {
    /** Optional debug name. */
    name?: string;
    /** Render pass compatibility. (Required) */
    renderPass: RenderPass;
    /** Attachment image views. (Required) */
    attachments: ImageView[];
    /** Framebuffer width in pixels. (Required) */
    width: number;
    /** Framebuffer height in pixels. (Required) */
    height: number;
    /** Number of array layers. Defaults to 1. */
    layers?: number;
}

/** A concrete set of image views used as render targets. */
declare class Framebuffer {
    /** Debug name. */
    readonly name: string;
    /** Framebuffer extent as [width, height]. */
    readonly extent: UVec2;
    /** Framebuffer width in pixels. */
    readonly width: number;
    /** Framebuffer height in pixels. */
    readonly height: number;
    /** Number of array layers. */
    readonly layers: number;
    /** Attachment image views. */
    readonly attachments: ImageView[];
    /** Render pass this framebuffer is compatible with. */
    readonly renderPass: RenderPass;

    /**
     * Creates a framebuffer.
     * @param options Framebuffer options.
     */
    constructor(options: FramebufferOptions);
}

/** Initial descriptor set layout binding definition. */
declare interface DescriptorSetLayoutBindingInit {
    /** Binding index. (Required) */
    binding: number;
    /** Descriptor type. (Required) */
    descriptorType: DescriptorType;
    /** Number of descriptors in the binding. Defaults to 1. */
    descriptorCount?: number;
    /** Shader stages that may access this binding (bitmask). (Required) */
    stageFlags: ShaderStage;
}

/** Resolved descriptor set layout binding. */
declare interface DescriptorSetLayoutBinding {
    /** Binding index. */
    binding: number;
    /** Descriptor type. */
    descriptorType: DescriptorType;
    /** Number of descriptors in the binding. */
    descriptorCount: number;
    /** Shader stages that may access this binding (bitmask). */
    stageFlags: ShaderStage;
}

/** Options for constructing a DescriptorSetLayout. */
declare interface DescriptorSetLayoutOptions {
    /** Optional debug name. */
    name?: string;
    /** List of descriptor bindings. (Required) */
    bindings: DescriptorSetLayoutBindingInit[];
}

/** Describes the resources (descriptors) available to shaders. */
declare class DescriptorSetLayout {
    /** Debug name. */
    readonly name: string;
    /** Resolved descriptor bindings. */
    readonly bindings: DescriptorSetLayoutBinding[];
    /** Number of bindings. */
    readonly bindingCount: number;

    /**
     * Creates a descriptor set layout.
     * @param options Descriptor set layout options.
     */
    constructor(options: DescriptorSetLayoutOptions);
}

/** Options for constructing a DescriptorSet. */
declare interface DescriptorSetOptions {
    /** Optional debug name. */
    name?: string;
    /** Descriptor set layout this set is allocated from. (Required) */
    layout: DescriptorSetLayout;
}

/** Single image+sampler descriptor element for a combined image sampler binding. */
declare interface DescriptorImageSamplerElement {
    /** Image view to sample. (Required) */
    imageView: ImageView;
    /** Sampler state. (Required) */
    sampler: Sampler;
    /** Explicit image layout override (defaults to eShaderReadOnlyOptimal). */
    imageLayout?: ImageLayout;
}

/** Single buffer descriptor element for uniform/storage buffer bindings. */
declare interface DescriptorBufferElement {
    /** Buffer resource. (Required) */
    buffer: Buffer;
    /** Byte offset into the buffer (default 0). */
    offset?: number;
    /** Byte range (default VK_WHOLE_SIZE -> treated as undefined for TS). */
    range?: number;
}

/** A write/update operation applied to a DescriptorSet. */
declare interface DescriptorSetWrite {
    /** Descriptor type of this write (eCombinedImageSampler, eUniformBuffer, eStorageBuffer). (Required) */
    type: DescriptorType;
    /** Binding index in the descriptor set layout. (Required) */
    binding: number;
    /** Optional array element index (dstArrayElement) to start the write at. Defaults to 0. */
    arrayElement?: number;
    /** Array of descriptor elements for this binding. */
    data: (DescriptorImageSamplerElement | DescriptorBufferElement)[];
}

/** Runtime descriptor set instance holding bound resources. */
declare class DescriptorSet {
    /** Debug name. */
    readonly name: string;
    /** Layout this set was allocated from. */
    readonly layout: DescriptorSetLayout;

    /**
     * Allocates a descriptor set from the given layout.
     * @param options Descriptor set options.
     */
    constructor(options: DescriptorSetOptions);

    /**
     * Updates descriptor bindings for this set.
     * Each write replaces the entire array at the given binding.
     * @param writes Array of descriptor writes.
     */
    update(writes: DescriptorSetWrite[]): void;
}

/** Options for constructing a PipelineLayout. */
declare interface PipelineLayoutOptions {
    /** Optional debug name. */
    name?: string;
    /** Descriptor set layouts used by the pipeline. (Required) */
    descriptorSetLayouts: DescriptorSetLayout[];
    /** Optional push constant ranges. Defaults to empty. */
    pushConstantRanges?: PushConstantRangeInit[];
    /** Pipeline layout creation flags (bitmask). Defaults to 0. */
    flags?: PipelineLayoutCreateFlags;
}

/** Initialization info for a single push constant range. */
interface PushConstantRangeInit {
    /** Shader stages bitmask that can access the range (combine ShaderStage enum values with |). */
    stages: ShaderStage;
    /** Byte offset of the range (defaults to 0). */
    offset?: number;
    /** Size of the range in bytes. (Required) */
    size: number;
}

/** Resolved push constant range in a pipeline layout. */
interface PushConstantRange {
    /** Shader stages bitmask that can access the range. */
    stages: number;
    /** Byte offset of the range. */
    offset: number;
    /** Size of the range in bytes. */
    size: number;
}

/** Fixed layout describing descriptor sets and push constants. */
declare class PipelineLayout {
    /** Debug name. */
    readonly name: string;
    /** Descriptor set layouts. */
    readonly descriptorSetLayouts: DescriptorSetLayout[];
    /** Push constant ranges. */
    readonly pushConstantRanges: PushConstantRange[];

    /**
     * Creates a pipeline layout.
     * @param options Pipeline layout options.
     */
    constructor(options: PipelineLayoutOptions);
}

/** Initial vertex buffer element definition. */
declare interface VertexBufferElementInit {
    /** Data type of the element (e.g., Float3). */
    type: VertexElementDataType;
    /** Semantic name (e.g., position, normal, uv). */
    name: string;
}

/** Resolved vertex buffer element. */
declare interface VertexBufferElement {
    /** Data type of the element. */
    type: VertexElementDataType;
    /** Semantic name. */
    name: string;
    /** Size in bytes. */
    size: number;
    /** Byte offset from the start of the vertex. */
    offset: number;
}

/** Options for constructing a VertexBufferLayout. */
declare interface VertexBufferLayoutOptions {
    /** List of vertex elements. (Required) */
    elements: VertexBufferElementInit[];
}

/** Describes the layout of vertex input data. */
declare class VertexBufferLayout {
    /** Stride in bytes between vertices. */
    readonly stride: number;
    /** Total number of 32-bit float components per vertex. */
    readonly floatCount: number;
    /** Resolved elements in the layout. */
    readonly elements: VertexBufferElement[];

    /**
     * Creates a vertex buffer layout.
     * @param options Vertex buffer layout options.
     */
    constructor(options: VertexBufferLayoutOptions);
}

/** Shader construction options from a source path. */
declare interface ShaderOptionsFromPath {
    /** Optional debug name. */
    name?: string;
    /** Path to the shader source/binary. */
    path: string;
    /** Entry point function name. Defaults to "main". */
    entryPoint?: string;
}

/** Shader construction options from binary data. */
declare interface ShaderOptionsFromBinary {
    /** Optional debug name. */
    name?: string;
    /** Compiled shader data. */
    binary: ArrayBuffer | ArrayBufferView;
    /** Entry point function name. Defaults to "main". */
    entryPoint?: string;
}

/** Union of supported shader construction options. */
declare type ShaderOptions = ShaderOptionsFromPath | ShaderOptionsFromBinary;

/** Compiled shader module. */
declare class Shader {
    /** Debug name. */
    readonly name: string;
    /** Entry point function name. */
    readonly entryPoint: string;

    /**
     * Creates a shader module.
     * @param options Shader creation options.
     */
    constructor(options: ShaderOptions);
}

/** Single shader stage used in a graphics pipeline. */
declare interface PipelineShaderStageInit {
    /** Shader stage (vertex, fragment, etc.). (Required) */
    stage: ShaderStage;
    /** Shader module. (Required) */
    module: Shader;
}

/** Color blend state for a color attachment. */
declare interface ColorBlendAttachmentStateInit {
    /** Color write mask (bitmask of RGBA components). */
    colorWriteMask?: ColorComponent;
    /** Enables alpha blending. */
    blendEnable?: boolean;
    /** Source color blend factor. */
    srcColorBlendFactor?: BlendFactor;
    /** Destination color blend factor. */
    dstColorBlendFactor?: BlendFactor;
    /** Color blend operation. */
    colorBlendOp?: BlendOp;
    /** Source alpha blend factor. */
    srcAlphaBlendFactor?: BlendFactor;
    /** Destination alpha blend factor. */
    dstAlphaBlendFactor?: BlendFactor;
    /** Alpha blend operation. */
    alphaBlendOp?: BlendOp;
}

/** Options for constructing a GraphicsPipeline targeting a fixed RenderPass. */
declare interface GraphicsPipelineOptions {
    /** Optional debug name. */
    name?: string;
    /** Pipeline layout describing descriptors and push constants. (Required) */
    pipelineLayout: PipelineLayout;
    /** Compatible render pass. (Required) */
    renderPass: RenderPass;
    /** Vertex buffer layout, if the pipeline consumes vertex input. */
    vertexBufferLayout?: VertexBufferLayout;
    /** Shader stages used by the pipeline. (Required) */
    shaderStages: PipelineShaderStageInit[];
    /** Rasterization polygon mode. Defaults to eFill. */
    polygonMode?: PolygonMode;
    /** Face culling mode. Defaults to eBack. */
    cullMode?: CullMode;
    /** Enables depth testing. Defaults to true. */
    depthTestEnable?: boolean;
    /** Enables depth writes. Defaults to true. */
    depthWriteEnable?: boolean;
    /** Depth comparison operation. Defaults to eLessOrEqual. */
    depthCompareOp?: CompareOp;
    /** Optional per-attachment color blend states. */
    colorBlendAttachments?: ColorBlendAttachmentStateInit[];
}

/** Graphics pipeline bound within a specific RenderPass. */
declare class GraphicsPipeline {
    /** Debug name. */
    readonly name: string;
    /** Pipeline layout used by this pipeline. */
    readonly pipelineLayout: PipelineLayout;
    /** Render pass compatibility of this pipeline. */
    readonly renderPass: RenderPass;

    /**
     * Creates a graphics pipeline.
     * @param options Graphics pipeline options.
     */
    constructor(options: GraphicsPipelineOptions);
}

/** Color attachment description for a dynamic graphics pipeline. */
declare interface DynamicColorAttachmentInit {
    /** Pixel format of the color attachment. (Required) */
    format: ImageFormat;
    /** Optional color blend state for this attachment. */
    blend?: ColorBlendAttachmentStateInit;
}

/** Options for constructing a DynamicGraphicsPipeline (no fixed render pass). */
declare interface DynamicGraphicsPipelineOptions {
    /** Optional debug name. */
    name?: string;
    /** Pipeline layout describing descriptors and push constants. (Required) */
    pipelineLayout: PipelineLayout;
    /** Vertex buffer layout, if the pipeline consumes vertex input. */
    vertexBufferLayout?: VertexBufferLayout;
    /** Shader stages used by the pipeline. (Required) */
    shaderStages: PipelineShaderStageInit[];
    /** Optional dynamic color attachments and their blend states. */
    colorAttachments?: DynamicColorAttachmentInit[];
    /** Optional depth attachment format. */
    depthAttachmentFormat?: ImageFormat;
    /** Optional stencil attachment format. */
    stencilAttachmentFormat?: ImageFormat;
    /** Rasterization polygon mode. Defaults to eFill. */
    polygonMode?: PolygonMode;
    /** Face culling mode. Defaults to eNone. */
    cullMode?: CullMode;
    /** Enables depth testing. Defaults to false. */
    depthTestEnable?: boolean;
    /** Enables depth writes. Defaults to false. */
    depthWriteEnable?: boolean;
    /** Depth comparison operation. Defaults to eLessOrEqual. */
    depthCompareOp?: CompareOp;
}

/** Graphics pipeline where attachments/formats are specified at bind-time. */
declare class DynamicGraphicsPipeline {
    /** Debug name. */
    readonly name: string;
    /** Pipeline layout used by this pipeline. */
    readonly pipelineLayout: PipelineLayout;

    /**
     * Creates a dynamic graphics pipeline.
     * @param options Dynamic graphics pipeline options.
     */
    constructor(options: DynamicGraphicsPipelineOptions);
}

/** Options for constructing a Buffer. */
declare interface BufferOptions {
    /** Optional debug name. */
    name?: string;
    /** Buffer size in bytes. (Required) */
    size: number;
    /** Usage flags bitmask describing how the buffer will be used. (Required) */
    usage: BufferUsageFlags;
}

/** GPU buffer resource. */
declare class Buffer {
    /**
     * Creates a GPU buffer.
     * @param options Buffer creation options.
     */
    constructor(options: BufferOptions);

    /**
     * Uploads data into the buffer starting at offset 0.
     * @param data Source data (ArrayBuffer, TypedArray, or DataView).
     */
    upload(data: ArrayBufferLike | ArrayBufferView): void;

    /**
     * Downloads the buffer contents into a new ArrayBuffer.
     * @returns A new ArrayBuffer containing the buffer data.
     */
    download(): ArrayBufferLike;
}

declare interface BlitImageOptions {
    /** Source image to read from. (Required) */
    sourceImage: Image;
    /** Destination image to write to. (Required) */
    destinationImage: Image;
    /** Source mip level (default 0). */
    sourceMipLevel?: number;
    /** Destination mip level (default 0). */
    destinationMipLevel?: number;
    /** Source region offset as [x,y,z] (defaults to [0,0,0]). */
    sourceOffset?: IVec3;
    /** Destination region offset as [x,y,z] (defaults to [0,0,0]). */
    destinationOffset?: IVec3;
    /** Source region extent as [width,height,depth]. (Required) */
    sourceExtent: IVec3;
    /** Destination region extent as [width,height,depth]. (Required) */
    destinationExtent: IVec3;
}

/** Usage flags for recording a CommandBuffer. (Bitmask) */
declare enum CommandBufferUsageFlags {
    /** The command buffer will be submitted and reset once. */
    eOneTimeSubmit,
    /** The command buffer will be used within a render pass continuation. */
    eRenderPassContinue,
    /** The command buffer may be resubmitted while already pending execution. */
    eSimultaneousUse,
}

/** Command buffer allocation level (Primary/Secondary). */
declare enum CommandBufferLevel {
    /** Primary command buffer (can be submitted directly). */
    ePrimary,
    /** Secondary command buffer (can be executed from primary). */
    eSecondary,
}

/** Records rendering and transfer commands for GPU execution. */
declare class CommandBuffer {
    /**
     * Creates a command buffer.
     * @param level Optional command buffer level (default CommandBufferLevel.ePrimary)
     */
    constructor(level?: CommandBufferLevel);

    /**
     * Begins recording commands.
     * @param flags Optional usage flags.
     */
    begin(flags?: CommandBufferUsageFlags): void;

    /** Ends command buffer recording. */
    end(): void;

    /**
     * Begins a render pass with the given framebuffer.
     * @param renderPass Render pass definition.
     * @param framebuffer Target framebuffer attachments.
     */
    beginRenderPass(renderPass: RenderPass, framebuffer: Framebuffer): void;

    /** Ends the current render pass. */
    endRenderPass(): void;

    /**
     * Binds a fixed render-pass graphics pipeline.
     * @param pipeline Graphics pipeline.
     */
    bindPipeline(pipeline: GraphicsPipeline): void;

    /**
     * Binds a dynamic graphics pipeline.
     * @param pipeline Dynamic graphics pipeline.
     */
    bindDynamicPipeline(pipeline: DynamicGraphicsPipeline): void;

    /**
     * Sets the viewport for subsequent draw calls.
     * @param offset Lower-left corner of the viewport.
     * @param extent Width and height of the viewport.
     */
    setViewport(offset: IVec2, extent: UVec2): void;

    /**
     * Sets the scissor rectangle for subsequent draw calls.
     * @param offset Lower-left corner of the scissor rectangle.
     * @param extent Width and height of the scissor rectangle.
     */
    setScissor(offset: IVec2, extent: UVec2): void;

    /**
     * Binds a vertex buffer for drawing.
     * @param buffer Vertex buffer.
     */
    bindVertexBuffer(buffer: Buffer): void;

    /**
     * Binds an index buffer for indexed drawing.
     * @param buffer Index buffer.
     */
    bindIndexBuffer(buffer: Buffer): void;

    /**
     * Issues a non-indexed draw call.
     * @param vertexCount Number of vertices to draw.
     * @param instanceCount Number of instances to draw (default 1).
     * @param firstVertex Index of the first vertex (default 0).
     * @param firstInstance First instance ID (default 0).
     */
    draw(vertexCount: number, instanceCount?: number, firstVertex?: number, firstInstance?: number): void;

    /**
     * Issues an indexed draw call.
     * @param indexCount Number of indices to draw.
     * @param instanceCount Number of instances to draw (default 1).
     * @param firstIndex Index of the first index (default 0).
     * @param vertexOffset Added to the vertex index before indexing (default 0).
     * @param firstInstance First instance ID (default 0).
     */
    drawIndexed(indexCount: number, instanceCount?: number, firstIndex?: number, vertexOffset?: number, firstInstance?: number): void;

    /** Draws a full-screen triangle (3 vertices). */
    drawFullscreenTriangle(): void;

    /**
     * Copies data from a buffer into an image.
     * @param buffer Source buffer.
     * @param image Destination image.
     */
    copyBufferToImage(buffer: Buffer, image: Image): void;

    /**
     * Copies data from an image into a buffer.
     * @param image Source image.
     * @param buffer Destination buffer.
     */
    copyImageToBuffer(image: Image, buffer: Buffer): void;

    /**
     * Blits (scales / copies) image data from a source image to a destination image.
     * @param options Options describing source/destination images, mip levels, offsets and extents.
     */
    blitImage(options: BlitImageOptions): void;

    /**
     * Begins dynamic rendering using the provided attachments/options.
     */
    beginRendering(options: BeginRenderingOptions): void;

    /** Ends dynamic rendering. */
    endRendering(): void;

    /**
     * Binds one or more descriptor sets for the currently bound pipeline layout.
     * @param options Binding options.
     */
    bindDescriptorSets(options: {
        /** Descriptor sets to bind starting at firstSet. (Required) */
        descriptorSets: DescriptorSet[];
        /** First set number (default 0). */
        firstSet?: number;
        /** Pipeline bind point (graphics or compute). Defaults to eGraphics. */
        bindPoint?: PipelineBindPoint;
    }): void;

    /**
     * Updates push constant values for a bound pipeline layout.
     */
    pushConstants(options: PushConstantsOptions): void;

    /**
     * Inserts an image layout transition barrier.
     */
    pipelineBarrier(options: PipelineBarrierOptions): void;
}

/** Rendering attachment used with beginRendering(). */
declare interface RenderingAttachmentInit {
    /** Image view used as an attachment. (Required) */
    imageView: ImageView;
    /** Load operation for the attachment (default eLoad). */
    loadOp?: AttachmentLoadOp;
    /** Store operation for the attachment (default eStore). */
    storeOp?: AttachmentStoreOp;
    /** Clear color used when loadOp is eClear (RGBA). Must be a Vec4 instance. */
    clearColor?: Vec4;
    /** Optional clear depth override for depth attachments. */
    clearDepth?: number;
    /** Optional clear stencil override for stencil attachments. */
    clearStencil?: number;
}

/** Options passed to CommandBuffer.beginRendering(). */
declare interface BeginRenderingOptions {
    /** Rendering flags bitmask. */
    flags?: number;
    /** Render area offset (default [0,0]). */
    offset?: IVec2;
    /** Render area extent in pixels (required). */
    extent: UVec2;
    /** Layer count (default 1). */
    layerCount?: number;
    /** View mask for multiview rendering (default 0). */
    viewMask?: number;
    /** Color attachments. */
    colorAttachments?: RenderingAttachmentInit[];
    /** Depth attachment. */
    depthAttachment?: RenderingAttachmentInit;
    /** Stencil attachment. */
    stencilAttachment?: RenderingAttachmentInit;
}

/** Options passed to CommandBuffer.pushConstants(). */
interface PushConstantsOptions {
    /** Pipeline layout declaring the target push constant range. (Required) */
    pipelineLayout: PipelineLayout;
    /** Shader stage flags bitmask indicating which stages receive the update (use ShaderStage enum values combined with |). (Required) */
    stages: number;
    /** Byte offset into the push constant range. (Required) */
    offset?: number;
    /** Source data (ArrayBuffer or TypedArray) to copy from. (Required) */
    data: ArrayBufferLike | ArrayBufferView;
    /** Optional number of bytes to write (defaults to data.byteLength). */
    size?: number;
}

/** Options passed to CommandBuffer.pipelineBarrier(). */
interface PipelineBarrierOptions {
    /** Target image to transition. (Required) */
    image: Image;
    /** Destination image layout after the barrier. (Required) */
    newLayout: ImageLayout;
    /** Base array layer to transition (default 0). */
    baseLayer?: number;
    /** Number of array layers to transition (default 1). */
    layerCount?: number;
    /** Base mip level to transition (default 0). */
    baseMipLevel?: number;
    /** Number of mip levels to transition (default 1). */
    mipLevelCount?: number;
}

/** Pipeline bind points for descriptor set binding. */
declare enum PipelineBindPoint {
    eGraphics,
    eCompute,
}

/**
 * Image formats supported by the engine.
 */
declare enum ImageFormat {
    eR8G8B8A8Unorm,
    eR8G8B8A8Srgb,
    eB8G8R8A8Unorm,
    eB8G8R8A8Srgb,
    eR16G16B16A16Sfloat,
    eR32G32B32A32Sfloat,
    eD16Unorm,
    eD24UnormS8Uint,
    eD32Sfloat,
    eD16UnormS8Uint,
    eD32SfloatS8Uint,
    eS8Uint,
}

/** Dimensionality of an Image resource. */
declare enum ImageType {
    e1D,
    e2D,
    e3D,
}

/** Image usage flags (bitmask). */
declare enum ImageUsageFlags {
    eTransferSrc,
    eTransferDst,
    eSampled,
    eStorage,
    eColorAttachment,
    eDepthStencilAttachment,
    eTransientAttachment,
    eInputAttachment,
}

/** ImageView dimensional type. */
declare enum ImageViewType {
    e1D,
    e2D,
    e3D,
    eCube,
    e1DArray,
    e2DArray,
    eCubeArray,
}

/** Component swizzle mapping. */
declare enum ComponentSwizzle {
    eIdentity,
    eZero,
    eOne,
    eR,
    eG,
    eB,
    eA,
}

/** ImageView creation flags (bitmask). */
declare enum ImageViewCreateFlags {
    eFragmentDensityMapDynamicEXT,
    eDescriptorBufferCaptureReplayEXT,
    eFragmentDensityMapDeferredEXT,
}

/** Sample count per pixel. */
declare enum SampleCount {
    e1 = 1,
    e2,
    e4,
    e8,
    e16,
    e32,
    e64,
}

/** Attachment load operations. */
declare enum AttachmentLoadOp {
    eLoad,
    eClear,
    eDontCare,
}

/** Attachment store operations. */
declare enum AttachmentStoreOp {
    eStore,
    eDontCare,
}

/** Image layouts (subset). */
declare enum ImageLayout {
    eUndefined,
    eGeneral,
    eColorAttachmentOptimal,
    eDepthStencilAttachmentOptimal,
    eDepthStencilReadOnlyOptimal,
    eShaderReadOnlyOptimal,
    eTransferSrcOptimal,
    eTransferDstOptimal,
    eDepthReadOnlyStencilAttachmentOptimal,
    eDepthAttachmentStencilReadOnlyOptimal,
    ePresentSrcKHR,
}

/** Buffer usage flags (bitmask). */
declare enum BufferUsageFlags {
    eTransferSrc,
    eTransferDst,
    eUniformTexelBuffer,
    eStorageTexelBuffer,
    eUniformBuffer,
    eStorageBuffer,
    eIndexBuffer,
    eVertexBuffer,
    eIndirectBuffer,
}

/** Descriptor set binding types. */
declare enum DescriptorType {
    eSampler,
    eCombinedImageSampler,
    eSampledImage,
    eStorageImage,
    eUniformTexelBuffer,
    eStorageTexelBuffer,
    eUniformBuffer,
    eStorageBuffer,
    eUniformBufferDynamic,
    eStorageBufferDynamic,
    eInputAttachment,
}

/** Shader stage flags (bitmask). */
declare enum ShaderStage {
    eVertex,
    eTessellationControl,
    eTessellationEvaluation,
    eGeometry,
    eFragment,
    eCompute,
    eAllGraphics,
    eAll,
}

/** Pipeline layout creation flags (bitmask). */
declare enum PipelineLayoutCreateFlags {
    eNone,
}

/** Vertex element data types. */
declare enum VertexElementDataType {
    Float,
    Float2,
    Float3,
}

/** Rasterization polygon fill mode. */
declare enum PolygonMode {
    eFill,
    eLine,
    ePoint,
}

/** Face culling mode (bitmask subset). */
declare enum CullMode {
    eNone,
    eFront,
    eBack,
    eFrontAndBack,
}

/** Depth comparison operation. */
declare enum CompareOp {
    eNever,
    eLess,
    eEqual,
    eLessOrEqual,
    eGreater,
    eNotEqual,
    eGreaterOrEqual,
    eAlways,
}

/** Color component write mask (bitmask). */
declare enum ColorComponent {
    eR,
    eG,
    eB,
    eA,
}

/** Blend factor used in color blending. */
declare enum BlendFactor {
    eZero,
    eOne,
    eSrcAlpha,
    eOneMinusSrcAlpha,
    eDstAlpha,
    eOneMinusDstAlpha,
}

/** Blend operation used in color blending. */
declare enum BlendOp {
    eAdd,
    eSubtract,
    eReverseSubtract,
    eMin,
    eMax,
}

/** Texture filtering mode. */
declare enum Filter {
    eNearest,
    eLinear,
}

/** Mipmap sampling mode. */
declare enum SamplerMipmapMode {
    eNearest,
    eLinear,
}

/** Texture address (wrap) mode. */
declare enum SamplerAddressMode {
    eRepeat,
    eMirroredRepeat,
    eClampToEdge,
    eClampToBorder,
    eMirrorClampToEdge,
}

/** Sampler border color value. */
declare enum BorderColor {
    eFloatTransparentBlack,
    eIntTransparentBlack,
    eFloatOpaqueBlack,
    eIntOpaqueBlack,
    eFloatOpaqueWhite,
    eIntOpaqueWhite,
}

