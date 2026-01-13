//@ skip if $addressBits <= 32
//@ runDefaultWasm("-m" "--useBBQJIT=1", "--useWasmMemory64=1", "--useWasmIPInt=0")
import { instantiate } from "../wabt-wrapper.js";
import * as assert from "../assert.js";

async function test() {
    let wat = `
    (module
        (memory (export "memory") i64 10 50)
        (func (export "write") (param $val i32) (param $addr i64)
            (i32.store (local.get $addr) (local.get $val))
        )
        (func (export "read") (param $addr i64) (result i32)
            (i32.load (local.get $addr))
        )
    )`;

    const instance = await instantiate(wat, {}, {reference_types: true});
    const {write, read} = instance.exports;

    const writeVal = 42;
    const writeAddr = BigInt(Number.MAX_SAFE_INTEGER + 1);
    write(writeVal, writeAddr);

    const readResult = read(writeAddr);
    assert.eq(readResult, writeVal);
}

await assert.asyncTest(test());
