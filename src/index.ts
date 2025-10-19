import { Profiler } from "./loadModule";

const p = new Profiler("calculating π");

p.start();
const tries = 100000;
let hits = 0;

p.push("main loop");
for (let i = 0; i < tries; ++i) {
    p.push("iteration");
    p.push("rng");
    const x = Math.random();
    const y = Math.random();
    p.pop();

    p.push("test");
    if (x * x + y * y <= 1) {
        ++hits;
    }
    p.pop();
    p.pop();
}
p.pop();
p.stop();

console.log(`π is about ${4 * hits / tries}`);
p.print();
