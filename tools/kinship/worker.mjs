import { parentPort, workerData } from 'node:worker_threads';
import { chainAt, titleOf } from './chains.mjs';

const { count, stride } = workerData;

parentPort.on('message', (first) => {
    const titles = [];
    for (let i = first; i < Math.min(first + stride, 4 * count); ++i) {
        const section = Math.floor(i / count);
        titles.push(titleOf(chainAt(i % count), section >= 2, section % 2 === 1));
    }
    parentPort.postMessage({ first, titles });
});
