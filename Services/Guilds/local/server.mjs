// Local guild service for tests: node Services/Guilds/local/server.mjs [--port 8787] [--host 0.0.0.0] [--data <folder>]
// Data and the signing key stay in Saved/GuildService (ignored by git). Testers reach it over Tailscale.
import { createServer } from 'node:http';
import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { webcrypto } from 'node:crypto';
import { fileURLToPath } from 'node:url';
import { openD1 } from './d1.mjs';
import { handle } from '../src/guilds.js';

const args = process.argv.slice(2);
const option = (name, fallback) => {
    const index = args.indexOf('--' + name);
    return index >= 0 && args[index + 1] ? args[index + 1] : fallback;
};
const root = fileURLToPath(new URL('../../..', import.meta.url));
const data = resolve(option('data', join(root, 'Saved', 'GuildService')));
const port = Number(option('port', 8787));
const host = option('host', '127.0.0.1');
mkdirSync(data, { recursive: true });

const keyFile = join(data, 'signing-key.jwk');
if (!existsSync(keyFile)) {
    const pair = await webcrypto.subtle.generateKey({ name: 'Ed25519' }, true, ['sign', 'verify']);
    writeFileSync(keyFile, JSON.stringify(await webcrypto.subtle.exportKey('jwk', pair.privateKey)));
}
const env = { DB: openD1(join(data, 'guilds.sqlite')), SIGNING_KEY: readFileSync(keyFile, 'utf8') };

const server = createServer(async (incoming, outgoing) => {
    const chunks = [];
    let size = 0;
    for await (const chunk of incoming) {
        size += chunk.length;
        if (size > 4096) { outgoing.writeHead(413).end(); return; }
        chunks.push(chunk);
    }
    const headers = new Headers();
    for (const [name, value] of Object.entries(incoming.headers)) if (typeof value === 'string') headers.set(name, value);
    headers.delete('cf-connecting-ip'); // Only the Worker receives this from a trusted edge.
    headers.set('x-shadyport-peer', incoming.socket.remoteAddress || 'local');
    const request = new Request(`http://${incoming.headers.host || 'localhost'}${incoming.url}`, {
        method: incoming.method,
        headers,
        body: ['GET', 'HEAD'].includes(incoming.method) ? undefined : Buffer.concat(chunks),
    });
    const response = await handle(request, env);
    outgoing.writeHead(response.status, Object.fromEntries(response.headers));
    outgoing.end(Buffer.from(await response.arrayBuffer()));
    console.log(`${new Date().toISOString()} ${incoming.method} ${incoming.url.split('?')[0]} ${response.status}`);
});
server.listen(port, host, () => {
    const key = JSON.parse(env.SIGNING_KEY).x;
    console.log(`Shadyport guild service on http://${host}:${port}  data=${data}`);
    console.log(`Ticket key (Ed25519): ${key}`);
});
const stop = () => server.close(() => { env.DB.close(); process.exit(0); });
process.on('SIGINT', stop);
process.on('SIGTERM', stop);
