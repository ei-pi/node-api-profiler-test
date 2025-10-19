declare class Profiler {
    constructor(name: string);

    start(): void;
    stop(): void;
    push(name: string): void;
    pop(): void;
    print(): void;
    toString(): string;
}

export interface Addon {
    readonly Profiler: typeof Profiler
}
