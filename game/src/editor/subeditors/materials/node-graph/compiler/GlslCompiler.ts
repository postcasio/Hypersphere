const GLSLC_PATH = '/opt/homebrew/bin/glslc';

export type GlslStage = 'fragment' | 'vertex' | 'compute' | 'none';

export class GlslCompiler {
    async compile(source: string, options?: { stage?: Exclude<GlslStage, 'none'> }): Promise<ArrayBuffer> {
        const stage = options?.stage ?? 'fragment';

        const args = [GLSLC_PATH, '-Ishaders'];
        if (stage) {
            args.push(`-fshader-stage=${stage}`);
        }
        args.push('-o', '-', '-');

        const subprocess = new Subprocess(args);
        subprocess.stdin.write((new TextEncoder()).encode(source));
        subprocess.stdin.close();

        const output = subprocess.stdout.readAll();
        const errorOutput = subprocess.stderr.readAll();

        const returnCode = subprocess.join();

        if (output.byteLength === 0) {
            const err = (new TextDecoder()).decode(errorOutput);
            console.log(source);
            console.error(`GLSL compilation failed with return code ${returnCode}:\n${err}`);
            throw new Error(`GLSL compilation failed:\n${returnCode}`);
        }

        return output;
    }
}