import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import test from 'node:test';
import { runInNewContext } from 'node:vm';

const html = readFileSync(new URL('../csv-viewer.html', import.meta.url), 'utf8');
const [, script] = html.match(/<script id="csv-format">([\s\S]*?)<\/script>/);
const { indexRecords, parseSynconvCsv } = runInNewContext(script + '\n({ indexRecords, parseSynconvCsv })');

test('appended CSV preserves physical line numbers and decodes only the selected row', async () => {
  const first = '0,0,0,0,1,1,8,1,1,3,3,00000000';
  const last = '0,0,0,0,1,1,16,1,1,7,7,00000000';
  const file = new Blob(['\r\n', first, '\r\n \t\r\nошибка\r\n', last, '\r\n\n']);
  const records = await indexRecords(file);
  assert.deepEqual(Array.from(records, row => row.line), [2, 4, 5]);
  const decode = async ({ start, end }) => parseSynconvCsv(await file.slice(start, end).text());
  assert.equal((await decode(records[0])).valueAt(0, 0), 3);
  await assert.rejects(decode(records[1]), /12 полей/);
  assert.equal((await decode(records.at(-1))).valueAt(0, 0), 7);
});

test('records span read chunks, accept a final row without a newline, and allow cancellation', async () => {
  const chunk = 1024 * 1024;
  const content = 'a'.repeat(chunk + 5);
  const file = new Blob([' '.repeat(chunk - 1), '\n', content, '\r\nend']);
  const records = await indexRecords(file);
  assert.equal(records.length, 2);
  for (const [i, expected] of [content, 'end'].entries()) {
    const { start, end, line } = records[i];
    assert.equal(line, 2 + i);
    assert.equal((await file.slice(start, end).text()).trim(), expected);
  }
  assert.equal((await indexRecords(new Blob([' \t\r\n']))).length, 0);
  assert.equal(await indexRecords(file, () => true), undefined);
});
