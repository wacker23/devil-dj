// P8-09: every code example in the user guide's Code Beat tutorial (docs/user-guide/04-code-beat.md) runs on the
// real pattern engine and plays something - so the guide can't drift away from the language.
import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import "../prelude.js";

const g = globalThis;
const guide = fileURLToPath(new URL("../../../docs/user-guide/04-code-beat.md", import.meta.url));

function run(code) {
    g.__beginEval();
    try {
        g.__completion = (0, eval)(`{${code}\n}`);
        return g.__endEval(1);
    } catch (e) {
        g.__abortEval();
        throw e;
    }
}

const blocks = [...readFileSync(guide, "utf8").matchAll(/```js\n([\s\S]*?)```/g)].map((m) => m[1]);

test("the tutorial has its examples", () => {
    assert.ok(blocks.length >= 10, `${blocks.length} code blocks`);
});

for (const [i, code] of blocks.entries()) {
    test(`tutorial example ${i + 1}: ${code.split("\n")[0].slice(0, 50)}`, () => {
        g.__setDJ?.(JSON.stringify({}));
        const reply = run(code);
        assert.ok(!/^error=/m.test(reply), reply);
        const events = g.__show(0, 4).split("\n").filter(Boolean);
        assert.ok(events.length > 0, "plays nothing in 4 cycles");
        run("hush()");
    });
}

// The inline snippets the text tells you to evaluate.
test("mute / unmute a named part, hush", () => {
    run('play("drums", s("bd*4, ~ cp, hh*8"))\nplay("bass", n("0 0 3 5").scale("E1:minor").s("subbass"))');
    assert.match(run('mute("bass")'), /muted=bass/);
    assert.doesNotMatch(run('unmute("bass")'), /muted=bass/);
    for (const snippet of ['s("bd*4").gain("1 0.5")', 's("myfolder:2")', 'setcpb(3); s("bd hh hh")', 'setbpm(126); s("bd*4")'])
        assert.ok(!/^error=/m.test(run(snippet)), snippet);
    run("hush()");
});
