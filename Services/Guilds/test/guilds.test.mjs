// node --test Services/Guilds/test/
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { webcrypto } from 'node:crypto';
import { openD1 } from '../local/d1.mjs';
import { handle, MAX_GUILD, Thief, Police, LAUNCH_SECONDS } from '../src/guilds.js';

async function service() {
    const pair = await webcrypto.subtle.generateKey({ name: 'Ed25519' }, true, ['sign', 'verify']);
    const env = { DB: openD1(':memory:'), SIGNING_KEY: JSON.stringify(await webcrypto.subtle.exportKey('jwk', pair.privateKey)), clock: 1_000_000 };
    env.now = () => env.clock;
    let peer = 0;
    const call = async (method, path, body, secret, ip) => {
        const headers = { 'content-type': 'application/json', 'x-shadyport-peer': ip ?? `10.0.0.${++peer % 250}` };
        if (secret) headers.authorization = 'Bearer ' + secret;
        const response = await handle(new Request('http://guilds' + path, { method, headers, body: body ? JSON.stringify(body) : undefined }), env);
        return { status: response.status, body: await response.json() };
    };
    const player = async alias => {
        const r = await call('POST', '/v1/players', { alias });
        assert.equal(r.status, 201, JSON.stringify(r.body));
        return r.body;
    };
    return { env, call, player, publicKey: pair.publicKey };
}

test('registers players and refuses bad names and secrets', async () => {
    const { call, player } = await service();
    const a = await player('Johnny');
    assert.match(a.tag, /^\d{4}$/);
    assert.equal((await call('POST', '/v1/players', { alias: 'way-too-long-name' })).status, 400);
    assert.equal((await call('GET', '/v1/me', null, 'x'.repeat(43))).status, 401);
    const me = await call('GET', '/v1/me', null, a.secret);
    assert.equal(me.body.me.alias, 'Johnny');
    assert.equal(me.body.guild, null);
});

test('limits registrations per address', async () => {
    const { call } = await service();
    for (let i = 0; i < 5; ++i) assert.equal((await call('POST', '/v1/players', { alias: 'Ana' + i }, null, '1.2.3.4')).status, 201);
    assert.equal((await call('POST', '/v1/players', { alias: 'Ana9' }, null, '1.2.3.4')).status, 429);
});

test('creates, finds, joins and leaves a guild, passing the lead on', async () => {
    const { call, player } = await service();
    const a = await player('Lider'), b = await player('Membro');
    assert.equal((await call('POST', '/v1/guilds', { name: 'Ratos do Cais', tag: 'rat', emblem: 'CLA1.AgECAA' }, a.secret)).status, 201);
    assert.equal((await call('POST', '/v1/guilds', { name: 'Outra', tag: 'RAT' }, b.secret)).status, 409);
    const found = await call('GET', '/v1/guilds?query=rat', null, b.secret);
    assert.equal(found.body.guilds.length, 1);
    const id = found.body.guilds[0].id;
    const joined = await call('POST', `/v1/guilds/${id}/join`, {}, b.secret);
    assert.equal(joined.body.guild.members.length, 2);
    await call('POST', `/v1/guilds/${id}/leave`, {}, a.secret);
    const after = await call('GET', '/v1/me', null, b.secret);
    assert.equal(after.body.me.role, 2, 'the remaining member leads');
    await call('POST', `/v1/guilds/${id}/leave`, {}, b.secret);
    assert.equal((await call('GET', '/v1/guilds?query=RAT', null, b.secret)).body.guilds.length, 0, 'an empty guild is removed');
});

test('a guild takes at most fifty members', async () => {
    const { call, player, env } = await service();
    const lead = await player('Chefe');
    const id = (await call('POST', '/v1/guilds', { name: 'Grande', tag: 'BIG' }, lead.secret)).body.guild.id;
    for (let i = 1; i < MAX_GUILD; ++i) {
        const p = await player('mem' + i);
        assert.equal((await call('POST', `/v1/guilds/${id}/join`, {}, p.secret)).status, 200);
    }
    const late = await player('Atrasado');
    const r = await call('POST', `/v1/guilds/${id}/join`, {}, late.secret);
    assert.equal(r.status, 409);
    assert.equal(r.body.error, 'This guild is full.');
    assert.equal((await env.DB.prepare('SELECT COUNT(*) AS n FROM players WHERE guild_id=?').bind(id).first()).n, MAX_GUILD);
});

test('squads: invite within the guild, three at most, signed ticket for the room', async () => {
    const { call, player, publicKey, env } = await service();
    const [a, b, c, d, outsider] = await Promise.all(['Ana', 'Bruno', 'Carla', 'Duarte', 'Fora'].map(player));
    const gid = (await call('POST', '/v1/guilds', { name: 'Cais', tag: 'CAI' }, a.secret)).body.guild.id;
    for (const p of [b, c, d]) await call('POST', `/v1/guilds/${gid}/join`, {}, p.secret);
    assert.equal((await call('POST', '/v1/squads', { side: 2 }, a.secret)).status, 400, 'civilians do not form squads');
    const sid = (await call('POST', '/v1/squads', { side: Thief }, a.secret)).body.squad.id;
    assert.equal((await call('POST', `/v1/squads/${sid}/invites`, { player: outsider.id }, a.secret)).status, 404);
    for (const p of [b, c]) assert.equal((await call('POST', `/v1/squads/${sid}/invites`, { player: p.id }, a.secret)).status, 200);
    assert.equal((await call('POST', `/v1/squads/${sid}/invites`, { player: d.id }, a.secret)).status, 409, 'two invites fill the squad');
    const seen = await call('GET', '/v1/me', null, b.secret);
    assert.deepEqual(seen.body.invites.map(i => [i.squad, i.from, i.side]), [[sid, 'Ana', Thief]]);
    for (const p of [b, c]) assert.equal((await call('POST', `/v1/squads/${sid}/accept`, {}, p.secret)).status, 200);
    assert.equal((await call('POST', `/v1/squads/${sid}/launch`, { address: '100.64.0.10:7777' }, b.secret)).status, 403);
    const launched = await call('POST', `/v1/squads/${sid}/launch`, { address: '100.64.0.10:7777' }, a.secret);
    const { ticket, address } = launched.body.squad.launch;
    assert.equal(address, '100.64.0.10:7777');
    const [bodyPart, signature] = ticket.split('.');
    const ok = await webcrypto.subtle.verify({ name: 'Ed25519' }, publicKey, Buffer.from(signature, 'base64url'), new TextEncoder().encode(bodyPart));
    assert.ok(ok, 'ticket signature');
    const payload = JSON.parse(Buffer.from(bodyPart, 'base64url'));
    assert.deepEqual(payload, { v: 1, s: sid, g: gid, t: 'CAI', m: '', d: Thief, p: [a.id, b.id, c.id], e: env.clock + LAUNCH_SECONDS });
    const forC = await call('GET', '/v1/me', null, c.secret);
    assert.equal(forC.body.squad.launch.ticket, ticket, 'members receive the same ticket');
    // A member leaving cancels the launch, the leader leaving passes the lead.
    await call('POST', `/v1/squads/${sid}/leave`, {}, a.secret);
    const left = await call('GET', '/v1/me', null, b.secret);
    assert.equal(left.body.squad.leader, b.id);
    assert.equal(left.body.squad.launch, null);
    const key = await call('GET', '/v1/key');
    assert.equal(key.body.ed25519, Buffer.from(await webcrypto.subtle.exportKey('raw', publicKey)).toString('base64url'));
});

test('invites expire and police squads stay police', async () => {
    const { call, player, env } = await service();
    const [a, b] = await Promise.all(['Agente', 'Cabo'].map(player));
    const gid = (await call('POST', '/v1/guilds', { name: 'Esquadra', tag: 'PSP' }, a.secret)).body.guild.id;
    await call('POST', `/v1/guilds/${gid}/join`, {}, b.secret);
    const sid = (await call('POST', '/v1/squads', { side: Police }, a.secret)).body.squad.id;
    await call('POST', `/v1/squads/${sid}/invites`, { player: b.id }, a.secret);
    env.clock += 601;
    assert.equal((await call('POST', `/v1/squads/${sid}/accept`, {}, b.secret)).status, 404);
    assert.equal((await call('GET', '/v1/me', null, b.secret)).body.invites.length, 0);
});
