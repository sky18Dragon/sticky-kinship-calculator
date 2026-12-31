// 生成 kinship 组件的称谓表 titles.kin。用法：npm ci && node generate.mjs
//
// 文件格式（小端）：
//   char[4]  "KIN1"
//   u16      最大链长
//   u16      称谓个数 N（第 0 个是空字符串，表示没有结果）
//   u16[4*C] 称谓编号，C 为关系链总数。依次为：女-正向、女-互查、男-正向、男-互查
//   u32[N+1] 各称谓在字符串区的起始位置
//   char[]   UTF-8 字符串区
import { writeFileSync } from 'node:fs';
import { availableParallelism } from 'node:os';
import { Worker } from 'node:worker_threads';
import { MAX_DEPTH, chainCount } from './chains.mjs';

const OUTPUT = new URL('../../devices/reterminal-sticky/targets/examples/epd_hello/'
    + 'components/kinship/data/titles.kin', import.meta.url);
const STRIDE = 500;

const count = chainCount(MAX_DEPTH);
const total = 4 * count;

function computeTitles() {
    const titles = new Array(total);
    let next = 0;
    let done = 0;
    return new Promise((resolve, reject) => {
        const workers = Array.from({ length: Math.max(1, availableParallelism() - 2) }, () => {
            const worker = new Worker(new URL('./worker.mjs', import.meta.url),
                { workerData: { count, stride: STRIDE } });
            const dispatch = () => {
                if (next < total) {
                    worker.postMessage(next);
                    next += STRIDE;
                } else {
                    worker.terminate();
                }
            };
            worker.on('error', reject);
            worker.on('message', ({ first, titles: part }) => {
                part.forEach((title, i) => { titles[first + i] = title; });
                done += part.length;
                process.stdout.write(`\r${done}/${total}`);
                if (done === total) {
                    resolve(titles);
                }
                dispatch();
            });
            dispatch();
            return worker;
        });
        console.log(`${workers.length} workers`);
    });
}

function encode(titles) {
    const unique = ['', ...[...new Set(titles)].filter(Boolean).sort()];
    const ids = new Map(unique.map((title, id) => [title, id]));
    if (unique.length > 0xFFFF) {
        throw new Error('称谓数量超过 u16 上限');
    }
    const strings = unique.map((title) => Buffer.from(title, 'utf8'));

    const header = Buffer.alloc(8);
    header.write('KIN1', 'latin1');
    header.writeUInt16LE(MAX_DEPTH, 4);
    header.writeUInt16LE(unique.length, 6);

    const index = Buffer.alloc(2 * titles.length);
    titles.forEach((title, i) => index.writeUInt16LE(ids.get(title), 2 * i));

    const offsets = Buffer.alloc(4 * (strings.length + 1));
    let position = 0;
    strings.forEach((string, i) => {
        offsets.writeUInt32LE(position, 4 * i);
        position += string.length;
    });
    offsets.writeUInt32LE(position, 4 * strings.length);
    return { data: Buffer.concat([header, index, offsets, ...strings]), unique };
}

const titles = await computeTitles();
const { data, unique } = encode(titles);
writeFileSync(OUTPUT, data);
const missing = titles.filter((title) => !title).length;
console.log(`\n${total} 条，${missing} 条无结果，${unique.length - 1} 种称谓，${data.length} 字节`);
