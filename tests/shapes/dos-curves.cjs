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
const names = ['Rectangle', 'Right Pennant', 'Left Pennant', 'Right Flag', 'Left Flag',
    'Slash Up', 'Slash Down', 'Taper Up', 'Taper Down', 'Taper Left', 'Taper Right',
    'Concave Up', 'Arch Up', 'Convex Up', 'Concave Down', 'Arch Down', 'Convex Down',
    'Double Convex', 'Double Concave', 'Receding Wave', 'Advancing Wave', 'Ribbon',
    'Kinky Ribbon', 'Eye', 'Teardrop', 'Over Paisley', 'Under Paisley'];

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
for (const [id, name] of names.entries()) {
    const offset = 125386 + (id-21)*26;
    // Rectangle bypasses the DOS record lookup.
    const record = id ? Array.from({length: 13}, (_, i) => word(offset + 2*i)) : Array(13).fill(0);
    const flags = record[12];
    const line = (a,b) => Array.from({length: 257}, (_, i) => a + (b-a)*i/256);
    const upper = flags & 4 ? edge(record.slice(0,6)) : line(record[0], record[5]);
    const lower = flags & 2 ? upper : flags & 1 ? upper.map(y => 65535-y) :
        flags & 8 ? edge(record.slice(6,12)) : line(record[6], record[11]);
    const min = Math.min(...upper), max = Math.max(...lower);
    const samples = upper.map((y,i) => [y-min, unit+lower[i]-max]);
    const spans = samples.map(([top,bottom]) => bottom-top);
    assert.ok(spans.every(h => h >= 0 && h <= unit));
    const checksum = samples.flat().reduce((h,v) => Math.imul(h^v, 16777619) >>> 0, 2166136261);
    result[name] = {id, record, checksum, minSpan: Math.min(...spans), maxSpan: Math.max(...spans),
        meanSpan: Math.floor(spans.reduce((a,b) => a+b, 0)/257), samples};
}
// Use the measured x ranges and edge samples from the C++ regression tests.
// Fit only vertical translation and scale, shared between the two edges.
function compare(name, samples, source) {
    const block = source.split('= table.LookupName(L"' + name + '")')[1].split(/const auto& \w+ = table/)[0];
    const sections = block.split(/for \(const (?:PointF|auto)& sample :/).slice(1);
    const pairs = sections.flatMap(section => {
        const [, left, width] = section.match(/\(sample\.[Xx] - (\d+)\.f\)\s*\/\s*(\d+)\.f/);
        function pair(x, y, side) {
            const pos = (x-left)*256/width;
            assert.ok(pos >= 0 && pos <= 256);
            const i = Math.min(255, Math.floor(pos));
            const a = samples[i][side], b = samples[i+1][side];
            return [(a + (pos-i)*(b-a))/unit, Number(y)];
        }
        if (block.includes('EdgeSample')) {
            return [...block.matchAll(/\{(\d+), (\d+), (\d+)\}/g)]
                .flatMap(([, x, top, bottom]) => [pair(x, top, 0), pair(x, bottom, 1)]);
        }
        const side = section.includes('.bottomFunc(') ? 1 : 0;
        return Array.from(section.matchAll(/PointF\((\d+), (\d+)\)/g), ([, x, y]) => pair(x, y, side));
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
    console.table(Object.entries(result).filter(([,data]) => data.id >= 7)
        .map(([name, data]) => compare(name, data.samples, source)));
} else {
    console.log(JSON.stringify(result));
}
