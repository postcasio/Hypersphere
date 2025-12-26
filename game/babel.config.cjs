module.exports = {
    presets: [
        [
            "@babel/preset-env",
            {
                targets: {browsers: ["last 2 versions", ">0.25%", "not dead"]},
                corejs: 3,
                modules: false,
                shippedProposals: true
            }
        ],
        ["@babel/preset-typescript",
            {
                allowDeclareFields: true
            }
        ],
    ],
    plugins:
        [
            // ["@babel/plugin-transform-typescript"],
            ["@babel/plugin-proposal-decorators", {"version": "2023-11"}],
            // ["@babel/plugin-transform-class-properties", { "loose": true }]
        ]
}
;
