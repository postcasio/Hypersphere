/** Assimp face wrapper (read-only). */
declare class AiFace {
    /** Number of vertex indices in this face. */
    readonly indexCount: number;
    /** Packed uint32 vertex indices. Backed by an ArrayBuffer. Length = indexCount. */
    readonly indices: ArrayBuffer;

    private constructor();
}

/** Assimp mesh wrapper (read-only). */
declare class AiMesh {
    /** Bitmask of primitive types (uses AiPrimitiveType flags). */
    readonly primitiveType: AiPrimitiveType;
    /** Number of vertices in the mesh. */
    readonly vertexCount: number;
    /** Number of faces in the mesh. */
    readonly faceCount: number;
    /** Array of face wrappers for this mesh. */
    readonly faces: AiFace[];
    /** Packed float vertex positions. Backed by an ArrayBuffer. Length = vertexCount * 3. */
    readonly vertices: ArrayBuffer;
    /** Packed float vertex normals. Backed by an ArrayBuffer. Length = vertexCount * 3 when present. */
    readonly normals: ArrayBuffer;
    /** Packed float vertex tangents. Backed by an ArrayBuffer. Length = vertexCount * 3 when present. */
    readonly tangents: ArrayBuffer;
    /** Packed float vertex bitangents. Backed by an ArrayBuffer. Length = vertexCount * 3 when present. */
    readonly bitangents: ArrayBuffer;
    /** Number of UV channels. */
    readonly uvComponentCount: number;
    /** Array of UV channel buffers. Each entry is an ArrayBuffer containing 2 (or more) components per vertex for that channel. */
    readonly uvs: ArrayBuffer[];
    /** Array of per-vertex color buffers. Each entry is an ArrayBuffer (e.g. RGBA floats). */
    readonly colors: ArrayBuffer[];
    /** Material index used by this mesh. */
    readonly materialIndex: number;
    /** Mesh name (may be empty). */
    readonly name: string;

    private constructor();
}

/** Assimp material wrapper (read-only). */
declare class AiMaterial {
    /** Material name (may be empty). */
    readonly name: string;

    private constructor();

    /** Returns number of textures referenced by this material. If type is provided, returns count for that aiTextureType. */
    getTextureCount(type: AiTextureType): number;

    /** Get texture info for the given texture type and index. Returns object with path and metadata. */
    getTexture(type: AiTextureType, index: number): AiTexture;
}

/** Assimp scene graph node (read-only). */
declare class AiNode {
    /** Node name (may be empty). */
    readonly name: string;
    /** Number of child nodes. */
    readonly childCount: number;
    /** Array of child nodes. */
    readonly children: AiNode[];
    /** Number of meshes referenced by this node. */
    readonly meshCount: number;
    /** Mesh indices referenced by this node (into AiScene.meshes). */
    readonly meshes: number[];

    private constructor();
}

/** Assimp scene wrapper returned by fs.readModel(). Read-only counts and mesh array. */
declare class AiScene {
    /** Number of meshes in the scene. */
    readonly meshCount: number;
    /** Array of mesh wrappers (length equals meshCount). */
    readonly meshes: AiMesh[];
    /** Array of material wrappers (length equals materialCount). */
    readonly materials: AiMaterial[];
    /** Root node of the scene graph. */
    readonly rootNode: AiNode;
    /** Number of materials in the scene. */
    readonly materialCount: number;
    /** Number of animations in the scene. */
    readonly animationCount: number;
    /** Number of embedded or referenced textures in the scene. */
    readonly textureCount: number;
    /** Number of lights defined in the scene. */
    readonly lightCount: number;
    /** Number of cameras defined in the scene. */
    readonly cameraCount: number;

    private constructor();
}

/** aiPrimitiveType bitflags. Use bitwise ops to test membership. */
declare enum AiPrimitiveType {
    Point,
    Line,
    Triangle,
    Polygon,
    NgonEncodingFlag,
}

// New enums for material texture APIs
declare enum AiTextureType {
    None,
    Diffuse,
    Specular,
    Ambient,
    Emissive,
    Height,
    Normals,
    Shininess,
    Opacity,
    Displacement,
    Lightmap,
    Reflection,
    BaseColor,
    NormalCamera,
    EmissionColor,
    Metalness,
    DiffuseRoughness,
    AmbientOcclusion,
    Unknown,
    Sheen,
    Clearcoat,
    Transmission,
}

declare enum AiTextureMapping {
    UV,
    Sphere,
    Cylinder,
    Box,
    Plane,
    Other,
}

declare enum AiTextureMapMode {
    Wrap,
    Clamp,
    Decal,
    Mirror,
}

declare enum AiTextureOp {
    Multiply,
    Add,
    Subtract,
    Divide,
    SmoothAdd,
    SignedAdd,
}

declare enum AiTextureFlags {
    Invert,
    UseAlpha,
    IgnoreAlpha,
}

/**
 * Information object returned by `AiMaterial.GetTexture` describing a single texture reference on a material.
 */
declare class AiTexture {
    /** Path to the texture as provided by the model (may be relative or an embedded identifier). */
    path: string;
    /** Mapping mode describing how the texture coordinates are interpreted. */
    mapping: AiTextureMapping;
    /** UV coordinate set index used by this texture. */
    uvIndex: number;
    /** Blend factor / weight for the texture (0..1 typical). */
    blend: number;
    /** Texture operation (multiply/add/etc). */
    op: AiTextureOp;
    /** Texture coordinate wrap / map mode. */
    mapMode: AiTextureMapMode;
}
