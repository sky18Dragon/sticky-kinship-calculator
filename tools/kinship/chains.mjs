// 枚举关系链并用 relationship.js 计算称谓。编号规则与 kinship 组件的 src/table.cpp 一致。
import relationship from 'relationship.js';

export const MAX_DEPTH = 5;
export const BRANCHES = 9;

// 前 8 个关系的编号固定；编号 8 是配偶，按当前人物的性别为夫或妻。
const RELATIVES = [
    ['爸爸', true], ['妈妈', false], ['儿子', true], ['女儿', false],
    ['哥哥', true], ['弟弟', true], ['姐姐', false], ['妹妹', false],
];
const SPOUSE = BRANCHES - 1;

// 长度为 1 到 depth 的关系链总数。
export function chainCount(depth) {
    let count = 0;
    for (let i = 1; i <= depth; ++i) {
        count += BRANCHES ** i;
    }
    return count;
}

// 第 index 条关系链，用编号数组表示。较短的链在前，同长度按九进制排列。
export function chainAt(index) {
    let depth = 1;
    while (index >= BRANCHES ** depth) {
        index -= BRANCHES ** depth;
        ++depth;
    }
    const chain = [];
    for (let i = 0; i < depth; ++i) {
        chain.unshift(index % BRANCHES);
        index = Math.floor(index / BRANCHES);
    }
    return chain;
}

// 返回以 / 分隔的称谓；没有结果时为空字符串。
export function titleOf(chain, male, reverse) {
    let currentMale = male;
    const words = chain.map((code) => {
        if (code === SPOUSE) {
            currentMale = !currentMale;
            return currentMale ? '老公' : '老婆';
        }
        const [word, isMale] = RELATIVES[code];
        currentMale = isMale;
        return word;
    });
    return relationship({ text: words.join('的'), sex: male ? 1 : 0, reverse }).join('/');
}
