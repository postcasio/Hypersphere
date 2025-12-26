export type ConstructorType<T, Args extends any[] = any[]> = new (...args: Args) => T;

export type FirstArg<C extends ConstructorType<any, any[]>> = ConstructorParameters<C> extends [infer U, ...any[]]
    ? U
    : undefined;