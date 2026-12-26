// The mock server must answer /api/settings like the box.
import test from 'node:test';
import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const SERVER = fileURLToPath(new URL('../../tools/mock-server.mjs', import.meta.url));
const DEFAULTS = { volumeMaxPct: 60, volumeReversed: false, model: 'classic', name: '' };

// Starts the server on a free port, runs fn(url), then stops it.
async function withServer(args, fn) {
  const child = spawn(process.execPath, [SERVER, '0', '--local', '--empty', ...args], { stdio: ['ignore', 'pipe', 'inherit'] });
  try {
    const url = await new Promise((resolve, reject) => {
      let out = '';
      child.stdout.on('data', (chunk) => {
        out += chunk;
        const m = out.match(/http:\/\/127\.0\.0\.1:\d+/);
        if (m) resolve(m[0]);
      });
      setTimeout(() => reject(new Error('server not ready')), 5000).unref();
      child.on('exit', (code) => reject(new Error(`server exited: ${code}`)));
    });
    await fn(url);
  } finally {
    child.kill();
  }
}

const put = (url, body) => fetch(url + '/api/settings', { method: 'PUT', body });

test('mock settings: defaults, partial updates that keep the other keys', { timeout: 10000 }, () => withServer([], async (url) => {
  assert.deepEqual(await (await fetch(url + '/api/settings')).json(), DEFAULTS);
  assert.deepEqual(await (await put(url, '{"name":"Sam"}')).json(), { ...DEFAULTS, name: 'Sam' });
  assert.deepEqual(await (await put(url, '{"model":"space"}')).json(), { ...DEFAULTS, name: 'Sam', model: 'space' });
  assert.equal((await (await put(url, '{"volumeMaxPct":5}')).json()).volumeMaxPct, 10);
  assert.equal((await (await put(url, '{"volumeReversed":true}')).json()).volumeReversed, true);
}));

test('mock settings: a long name is cut between two characters, like the box', { timeout: 10000 }, () => withServer([], async (url) => {
  const name = (await (await put(url, JSON.stringify({ name: `  ${'a'.repeat(39)}é` }))).json()).name;  // check-release: allow
  assert.equal(name, 'a'.repeat(39));
}));

test('mock settings: wrong type or empty object -> 400, nothing changes', { timeout: 10000 }, () => withServer([], async (url) => {
  for (const body of ['{}', '[]', 'null', 'x', '{"volumeMaxPct":"60"}', '{"volumeReversed":1}',
    '{"model":"unicorn"}', '{"name":5}', '{"other":1}',
    '{"name":"Sam","volumeMaxPct":1.5}']) {
    const res = await put(url, body);
    assert.equal(res.status, 400, body);
    assert.deepEqual(await res.json(), { error: 'Invalid setting' });
  }
  assert.deepEqual(await (await fetch(url + '/api/settings')).json(), DEFAULTS);
}));

test('mock settings: --old-box sends and takes only the volume', { timeout: 10000 }, () => withServer(['--old-box'], async (url) => {
  assert.deepEqual(await (await fetch(url + '/api/settings')).json(), { volumeMaxPct: 60 });
  assert.equal((await put(url, '{"name":"Sam"}')).status, 400);
}));
