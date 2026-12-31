// 随机抽取关系链，用 relationship.js 重新计算，与 C++ 查表结果比较。
// 用法：node verify.mjs <kinship_dump 路径> <分片序号> <分片总数>
import { spawnSync } from 'node:child_process';
import { MAX_DEPTH, chainAt, chainCount, titleOf } from './chains.mjs';

const [program, shardText, shardsText] = process.argv.slice(2);
const shard = Number(shardText);
const SAMPLES = Math.floor(2400 / Number(shardsText));

// 固定种子的线性同余随机数，失败时可以重现。
let state = 20261231 + shard;
const random = (limit) => {
    state = (Math.imul(state, 1664525) + 1013904223) >>> 0;
    return Math.floor((state / 2 ** 32) * limit);
};

const total = chainCount(MAX_DEPTH);
const cases = Array.from({ length: SAMPLES }, (_, i) => ({
    // 一半取自 3 步以内，避免抽样几乎全是 5 步。
    chain: chainAt(random(i % 2 === 0 ? chainCount(3) : total)),
    male: random(2) === 1,
    reverse: random(2) === 1,
}));

const input = cases
    .map(({ chain, male, reverse }) => [Number(male), Number(reverse), ...chain].join(' '))
    .join('\n');
const result = spawnSync(program, { input, encoding: 'utf8' });
if (result.status !== 0) {
    throw new Error(result.stderr);
}
const actual = result.stdout.split('\n');
cases.forEach(({ chain, male, reverse }, i) => {
    const expected = titleOf(chain, male, reverse);
    if (actual[i] !== expected) {
        throw new Error(`${chain} 男=${male} 互查=${reverse}：表中「${actual[i]}」，应为「${expected}」`);
    }
});
console.log(`${cases.length} 条一致`);
