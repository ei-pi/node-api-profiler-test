import { createRequire } from "node:module";
import type { Addon } from "../addon/addon";

const addon: Addon = createRequire(import.meta.url)("../build/Release/node-api-profiler-test.node");

export const Profiler = addon.Profiler;
