// Offline analysis only. Read the user's DOS file without executing it.
const fs = require('node:fs');
const crypto = require('node:crypto');
const assert = require('node:assert/strict');
if (!process.argv[2]) throw new Error('Usage: node dos-curves.cjs BANNER.EXE [--compare]');
const exe = fs.readFileSync(process.argv[2]);
assert.equal(crypto.createHash('sha256').update(exe).digest('hex'),
    '3bf40cbaccc461e26d390b5e707888b92a60feaf8c6e0fc4bbd3060eca7637bc',
    'Offsets are specific to the investigated BANNER.EXE');

const unit = 16384;
const word = offset => exe.readUInt16LE(offset);
const weights = i => 118098 + (i - 1)*4;
for (let i = 1; i < 360; ++i) {
    const t = i/360;
    assert.equal(word(weights(i)), Math.round(65536*(1-t)**3));
    assert.equal(word(weights(i)+2), Math.round(65536*3*t*(1-t)**2));
}
const shapes = { Ribbon: 21, 'Kinky Ribbon': 22, Teardrop: 24,
    'Over Paisley': 25, 'Under Paisley': 26 };

function edge([y0, x1, y1, x2, y2, y3]) {
    // The DOS table stores only the first two Bernstein weights.
    const points = [[0, y0]];
    for (let i = 1; i < 360; ++i) {
        const a = weights(i), b = weights(360 - i);
        const blend = (p, q, r, s) => Math.round((word(a)*p + word(a+2)*q
            + word(b+2)*r + word(b)*s) / 65536);
        points.push([blend(0, x1*64, x2*64, unit), blend(y0, y1, y2, y3)]);
    }
    points.push([unit, y3]);
    let j = 0;
    return Array.from({length: 257}, (_, i) => {
        const x = i*64;
        while (points[j][0] < x) ++j;
        const [right, y] = points[j];
        if (right === x) return y;
        const [left, prev] = points[j-1];
        return prev + Math.trunc((y-prev)*(x-left)/(right-left));
    });
}

const result = {};
for (const [name, id] of Object.entries(shapes)) {
    const offset = 125386 + (id-21)*26;
    const record = Array.from({length: 13}, (_, i) => word(offset + 2*i));
    const flags = record[12];
    assert.ok(flags === 12 || flags === 13);
    const upper = edge(record.slice(0,6));
    const lower = flags & 1 ? upper.map(y => 65535-y) : edge(record.slice(6,12));
    const min = Math.min(...upper), max = Math.max(...lower);
    const samples = upper.map((y,i) => [y-min, unit+lower[i]-max]);
    const spans = samples.map(([top,bottom]) => bottom-top);
    assert.ok(spans.every(h => h > 0 && h <= unit));
    result[name] = {id, record, minSpan: Math.min(...spans), maxSpan: Math.max(...spans),
        meanSpan: Math.floor(spans.reduce((a,b) => a+b, 0)/257), samples};
}
// Use the measured x ranges and edge samples from the C++ regression tests.
// Fit only vertical translation and scale, shared between the two edges.
function compare(name, samples, source) {
    const block = source.split('= table.LookupName(L"' + name + '")')[1];
    const sections = block.split('for (const PointF& sample :').slice(1,3);
    const pairs = sections.flatMap((section, side) => {
        const [, left, width] = section.match(/\(sample\.X - (\d+)\.f\)\s*\/\s*(\d+)\.f/);
        return Array.from(section.matchAll(/PointF\((\d+), (\d+)\)/g), ([, x, y]) => {
            const pos = (x-left)*256/width;
            assert.ok(pos >= 0 && pos <= 256);
            const i = Math.min(255, Math.floor(pos));
            const a = samples[i][side], b = samples[i+1][side];
            return [(a + (pos-i)*(b-a))/unit, Number(y)];
        });
    });
    const mean = fn => pairs.reduce((sum, p) => sum + fn(...p), 0)/pairs.length;
    const mx = mean(x => x), my = mean((x,y) => y);
    const scale = mean((x,y) => (x-mx)*(y-my))/mean(x => (x-mx)**2);
    const error = (x,y) => Math.abs(y-my-scale*(x-mx));
    assert.ok(Number.isFinite(scale) && scale > 0);
    return {name, count: pairs.length, meanPixels: mean(error).toFixed(2),
        maxPixels: Math.max(...pairs.map(p => error(...p))).toFixed(2)};
}

if (process.argv[3] === '--compare') {
    const source = fs.readFileSync(require('node:path').join(__dirname, 'check.cpp'), 'utf8');
    console.table(Object.entries(result).map(([name, data]) => compare(name, data.samples, source)));
} else {
    console.log(JSON.stringify(result));
}
