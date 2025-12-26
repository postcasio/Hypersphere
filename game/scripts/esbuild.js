#!/usr/bin/env node
// esbuild script to compile each .ts file from src/ into dist/ without bundling.
// Usage: node scripts/esbuild.js [development|production]

const esbuild = require('esbuild');
const path = require('path');
const fs = require('fs');

const mode = process.argv[2] || 'production';
const isDev = mode === 'development';

const outDir = path.resolve(__dirname, '..', 'dist');

// Ensure outDir exists
fs.mkdirSync(outDir, {recursive: true});


(async () => {
    try {

        await esbuild.build({
            entryPoints: [path.resolve(__dirname, '..', 'src', 'main.ts')],
            bundle: true,
            outfile: 'dist/main.js',
            platform: 'browser',
            target: ['es2019'],
            sourcemap: true,
            minify: !isDev,
            // Disable identifier/property name mangling while still allowing other minification
            // (so function/class names and identifiers are preserved).
            minifyIdentifiers: false,
            keepNames: true,
            format: 'esm',
            tsconfig: path.resolve(__dirname, '..', 'tsconfig.json'),
            logLevel: 'info'
        });

        // console.log(`Built -> ${path.relative(process.cwd(), outFile)}`);

    } catch (err) {
        console.error(err);
        process.exit(1);
    }
})();
