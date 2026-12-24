// node --test Services/Guilds/test/
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { webcrypto } from 'node:crypto';
import { openD1 } from '../local/d1.mjs';
import { handle, MAX_GUILD, Thief, Police, Civilian, LAUNCH_SECONDS } from '../src/guilds.js';

const emblem = (name, tag, design = [2, 1, 2, 0]) =>
    'CLA1.' + Buffer.from(JSON.stringify([...design, name, tag])).toString('base64url');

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
    assert.equal((await player('MadManMarcus14')).alias, 'MadManMarcus14');
    assert.equal((await call('POST', '/v1/players', { alias: 'MadManMarcus_15' })).status, 400);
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
    assert.equal((await call('POST', '/v1/guilds', { name: 'Ratos do Cais', tag: 'rat', emblem: emblem('Ratos do Cais', 'RAT'), open: true }, a.secret)).status, 201);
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
    const id = (await call('POST', '/v1/guilds', { name: 'Grande', tag: 'BIG', open: true }, lead.secret)).body.guild.id;
    for (let i = 1; i < MAX_GUILD - 1; ++i) {
        const p = await player('mem' + i);
        assert.equal((await call('POST', `/v1/guilds/${id}/join`, {}, p.secret)).status, 200);
    }
    const finalists = await Promise.all(['Finalista', 'Atrasado'].map(player));
    const results = await Promise.all(finalists.map(p => call('POST', `/v1/guilds/${id}/join`, {}, p.secret)));
    assert.deepEqual(results.map(r => r.status).sort(), [200, 409]);
    assert.equal(results.find(r => r.status === 409).body.error, 'This guild is full.');
    assert.equal((await env.DB.prepare('SELECT COUNT(*) AS n FROM players WHERE guild_id=?').bind(id).first()).n, MAX_GUILD);
});

test('squads: invite within the guild, three at most, signed ticket for the room', async () => {
    const { call, player, publicKey, env } = await service();
    const [a, b, c, d, outsider] = await Promise.all(['Ana', 'Bruno', 'Carla', 'Duarte', 'Fora'].map(player));
    const gid = (await call('POST', '/v1/guilds', { name: 'Cais', tag: 'CAI', open: true }, a.secret)).body.guild.id;
    for (const p of [b, c, d]) await call('POST', `/v1/guilds/${gid}/join`, {}, p.secret);
    assert.equal((await call('POST', '/v1/squads', { side: 3 }, a.secret)).status, 400);
    const sid = (await call('POST', '/v1/squads', { side: Thief }, a.secret)).body.squad.id;
    assert.equal((await call('POST', `/v1/squads/${sid}/invites`, { player: outsider.id }, a.secret)).status, 404);
    for (const p of [b, c]) assert.equal((await call('POST', `/v1/squads/${sid}/invites`, { player: p.id }, a.secret)).status, 200);
    assert.equal((await call('POST', `/v1/squads/${sid}/invites`, { player: d.id }, a.secret)).status, 409, 'two invites fill the squad');
    const seen = await call('GET', '/v1/me', null, b.secret);
    assert.deepEqual(seen.body.invites.map(i => [i.squad, i.from, i.side]), [[sid, 'Ana', Thief]]);
    for (const p of [b, c]) assert.equal((await call('POST', `/v1/squads/${sid}/accept`, {}, p.secret)).status, 200);
    assert.equal((await call('POST', `/v1/squads/${sid}/launch`, { address: '100.64.0.10:7777' }, b.secret)).status, 403);
    const launched = await call('POST', `/v1/squads/${sid}/launch`, { address: '100.64.0.10:7777' }, a.secret);
    assert.deepEqual(launched.body.squad.launch, { until: env.clock + LAUNCH_SECONDS });
    const { ticket, address } = (await call('GET', `/v1/squads/${sid}/ticket`, null, a.secret)).body;
    assert.equal(address, '100.64.0.10:7777');
    const [bodyPart, signature] = ticket.split('.');
    const ok = await webcrypto.subtle.verify({ name: 'Ed25519' }, publicKey, Buffer.from(signature, 'base64url'), new TextEncoder().encode(bodyPart));
    assert.ok(ok, 'ticket signature');
    const payload = JSON.parse(Buffer.from(bodyPart, 'base64url'));
    assert.deepEqual(payload, { v: 1, s: sid, g: gid, t: 'CAI', m: '', d: Thief, p: [a.id, b.id, c.id], e: env.clock + LAUNCH_SECONDS });
    assert.equal((await call('GET', `/v1/squads/${sid}/ticket`, null, c.secret)).body.ticket, ticket, 'members receive the same ticket');
    assert.equal((await call('GET', `/v1/squads/${sid}/ticket`, null, outsider.secret)).status, 404);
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
    const gid = (await call('POST', '/v1/guilds', { name: 'Esquadra', tag: 'PSP', open: true }, a.secret)).body.guild.id;
    await call('POST', `/v1/guilds/${gid}/join`, {}, b.secret);
    const sid = (await call('POST', '/v1/squads', { side: Police }, a.secret)).body.squad.id;
    await call('POST', `/v1/squads/${sid}/invites`, { player: b.id }, a.secret);
    env.clock += 601;
    assert.equal((await call('POST', `/v1/squads/${sid}/accept`, {}, b.secret)).status, 404);
    assert.equal((await call('GET', '/v1/me', null, b.secret)).body.invites.length, 0);
});

test('closed guilds use the inbox and officers can judge requests', async () => {
    const { call, player } = await service();
    const [lead, officer, recruit] = await Promise.all(['Chefe', 'Cabo', 'Novo'].map(player));
    const created = await call('POST', '/v1/guilds', { name: 'Estiva', tag: 'EST' }, lead.secret);
    const id = created.body.guild.id;
    assert.equal(created.body.guild.open, false);
    assert.equal((await call('POST', `/v1/guilds/${id}/join`, {}, officer.secret)).status, 202);
    const path = `/v1/guilds/${id}/requests/${officer.id}`;
    assert.equal((await call('POST', path, { accept: true }, recruit.secret)).status, 403);
    const pending = (await call('GET', '/v1/me', null, lead.secret)).body.requests;
    assert.deepEqual(pending, [{ id: officer.id, player: officer.id, name: officer.alias, tag: officer.tag, from: officer.alias }]);
    assert.equal((await call('POST', path, { accept: true }, lead.secret)).body.guild.members.length, 2);
    await call('POST', `/v1/guilds/${id}/members/${officer.id}`, { action: 'promote' }, lead.secret);
    const send = () => call('POST', `/v1/guilds/${id}/invites`, { player: recruit.alias + '#' + recruit.tag }, officer.secret);
    const sent = await send();
    assert.equal(sent.status, 201);
    const inviteId = sent.body.sent[0].id;
    const received = (await call('GET', '/v1/me', null, recruit.secret)).body.incoming;
    assert.deepEqual(received, [{ id: inviteId, player: officer.id, name: 'Estiva', tag: 'EST', from: 'Cabo' }]);
    assert.equal((await call('POST', `/v1/guild-invites/${inviteId}/accept`, {}, recruit.secret)).body.guild.members.length, 3);
    assert.equal((await call('PATCH', `/v1/guilds/${id}`, { open: true }, officer.secret)).status, 403);
    const coat = emblem('Estiva', 'EST');
    const updated = await call('PATCH', `/v1/guilds/${id}`, { open: true, emblem: coat }, lead.secret);
    assert.equal(updated.body.guild.open, true);
    assert.equal(updated.body.guild.emblem, coat);
    assert.equal((await call('DELETE', `/v1/guilds/${id}`, null, lead.secret)).body.guild, null);
    assert.equal((await call('GET', '/v1/me', null, recruit.secret)).body.guild, null);
});

test('guild invitations respect decline cooldown, expiry, cancellation and blocks', async () => {
    const { call, player, env } = await service();
    const [a, b] = await Promise.all(['Chefe', 'Cabo'].map(player));
    const id = (await call('POST', '/v1/guilds', { name: 'Estiva', tag: 'EST' }, a.secret)).body.guild.id;
    const send = () => call('POST', `/v1/guilds/${id}/invites`, { player: b.id }, a.secret);
    const route = invite => '/v1/guild-invites/' + invite.body.sent[0].id;
    const first = await send();
    assert.equal((await call('POST', route(first) + '/decline', {}, b.secret)).status, 200);
    assert.equal((await send()).status, 409);
    env.clock += 86400;
    assert.equal((await call('DELETE', route(await send()), null, a.secret)).status, 200);
    const expired = route(await send());
    env.clock += 72 * 3600;
    assert.equal((await call('POST', expired + '/accept', {}, b.secret)).status, 404);
    const fresh = route(await send());
    assert.equal((await call('PUT', `/v1/blocks/${a.id}`, null, b.secret)).body.blocked[0].id, a.id);
    assert.equal((await call('POST', fresh + '/accept', {}, b.secret)).status, 404);
    assert.equal((await send()).status, 404);
    assert.equal((await call('DELETE', `/v1/blocks/${a.id}`, null, b.secret)).body.blocked.length, 0);
    assert.equal((await send()).status, 201);
});

test('revision tracks the inbox and the roster shows presence for 60 seconds', async () => {
    const { call, player, env } = await service();
    const [a, b] = await Promise.all(['Chefe', 'Cabo'].map(player));
    const id = (await call('POST', '/v1/guilds', { name: 'Estiva', tag: 'EST', open: true }, a.secret)).body.guild.id;
    const ping = (p, location = 'menu', profile) => call('POST', '/v1/presence', { location, profile, availability: 1 }, p.secret);
    const r = (await ping(b)).body.revision;
    await call('POST', `/v1/guilds/${id}/invites`, { player: b.id }, a.secret);
    assert.notEqual((await ping(b)).body.revision, r);
    await call('POST', `/v1/guilds/${id}/join`, {}, b.secret);
    await ping(b, 'bay', Civilian);
    const r2 = (await ping(a)).body.revision;
    env.clock += 59;
    assert.equal((await ping(a)).body.revision, r2);
    env.clock += 1;
    assert.equal((await ping(a)).body.revision, r2);
    const member = (await call('GET', '/v1/me', null, a.secret)).body.guild.members.find(m => m.id === b.id);
    assert.equal(member.online, false);
    assert.equal(member.profile, null);
    const squad = (await call('POST', '/v1/squads', { side: Civilian }, a.secret)).body.squad;
    await ping(b, 'bay', Police);
    assert.equal((await call('POST', `/v1/squads/${squad.id}/invites`, { player: b.id }, a.secret)).status, 409);
    await ping(b);
    assert.equal((await call('POST', `/v1/squads/${squad.id}/invites`, { player: b.id }, a.secret)).status, 200);
    const accepted = await call('POST', `/v1/squads/${squad.id}/accept`, {}, b.secret);
    assert.equal(accepted.body.squad.side, Civilian);
    assert.equal(accepted.body.guild.members.find(m => m.id === b.id).size, 2);
});

test('six squad invites per minute and ten guild invites per ten minutes', async () => {
    const { call, player, env } = await service();
    const [a, b, c] = await Promise.all(['Chefe', 'Cabo', 'Novo'].map(player));
    const id = (await call('POST', '/v1/guilds', { name: 'Estiva', tag: 'EST', open: true }, a.secret)).body.guild.id;
    await call('POST', `/v1/guilds/${id}/join`, {}, b.secret);
    const sid = (await call('POST', '/v1/squads', { side: Civilian }, a.secret)).body.squad.id;
    const sendSquad = () => call('POST', `/v1/squads/${sid}/invites`, { player: b.id }, a.secret);
    for (let i = 0; i < 6; i++) assert.equal((await sendSquad()).status, 200);
    assert.equal((await sendSquad()).status, 429);
    env.clock += 60;
    assert.equal((await sendSquad()).status, 200);
    const sendGuild = () => call('POST', `/v1/guilds/${id}/invites`, { player: c.id }, a.secret);
    for (let i = 0; i < 10; i++) {
        const sent = await sendGuild();
        assert.equal(sent.status, 201);
        assert.equal((await call('DELETE', '/v1/guild-invites/' + sent.body.sent[0].id, null, a.secret)).status, 200);
    }
    assert.equal((await sendGuild()).status, 429);
    env.clock += 600;
    assert.equal((await sendGuild()).status, 201);
});

test('players can have five pending requests and they expire after seven days', async () => {
    const { call, player, env } = await service();
    const candidate = await player('Novo');
    const guilds = [];
    for (let i = 0; i < 6; i++) {
        const lead = await player('Chefe' + i);
        const { body } = await call('POST', '/v1/guilds', { name: 'Estiva ' + i, tag: 'ES' + 'ABCDEF'[i] }, lead.secret);
        guilds.push({ id: body.guild.id, lead });
    }
    const join = id => call('POST', `/v1/guilds/${id}/join`, {}, candidate.secret);
    for (const guild of guilds.slice(0, 5)) assert.equal((await join(guild.id)).status, 202);
    assert.equal((await join(guilds[5].id)).status, 409);
    env.clock += 7 * 86400;
    const { id, lead } = guilds[0];
    assert.equal((await call('POST', `/v1/guilds/${id}/requests/${candidate.id}`, { accept: true }, lead.secret)).status, 404);
    assert.equal((await join(guilds[5].id)).status, 202);
});

test('identity ticket binds to the challenge and recovery consumes the code atomically', async () => {
    const { call, player, env, publicKey } = await service();
    const a = await player('Chefe');
    const challenge = '0123456789abcdef'.repeat(2);
    assert.equal((await call('POST', '/v1/identity/ticket', { challenge: 'bad' }, a.secret)).status, 400);
    const issued = await call('POST', '/v1/identity/ticket', { challenge }, a.secret);
    const [encoded, signature] = issued.body.ticket.split('.');
    assert.ok(await webcrypto.subtle.verify('Ed25519', publicKey, Buffer.from(signature, 'base64url'), new TextEncoder().encode(encoded)));
    assert.deepEqual(JSON.parse(Buffer.from(encoded, 'base64url')), {
        v: 2, id: a.id, alias: a.alias, tag: a.tag, g: '', t: '', m: '', c: challenge, e: env.clock + 60,
    });
    const { code } = (await call('POST', '/v1/identity/recovery', {}, a.secret)).body;
    const results = await Promise.all([1, 2].map(() => call('POST', '/v1/identity/restore', { code })));
    assert.deepEqual(results.map(r => r.status).sort(), [200, 404]);
    const restored = results.find(r => r.status === 200).body;
    assert.equal(restored.id, a.id);
    assert.notEqual(restored.secret, a.secret);
    assert.equal((await call('GET', '/v1/me', null, a.secret)).status, 401);
    assert.equal((await call('GET', '/v1/me', null, restored.secret)).status, 200);
});

test('emblems must decode to the exact guild identity and an in-range design', async () => {
    const { call, player } = await service();
    const a = await player('Chefe');
    const create = coat => call('POST', '/v1/guilds', { name: 'Estiva', tag: 'EST', emblem: coat }, a.secret);
    for (const bad of ['CLA1.e30', emblem('Outra', 'EST'), emblem('Estiva', 'OUT'), emblem('Estiva', 'EST', [7, 0, 0, 0])]) {
        assert.equal((await create(bad)).status, 400);
    }
    const created = await create(emblem('Estiva', 'EST', [6, 11, 6, 4]));
    assert.equal(created.status, 201);
    const path = '/v1/guilds/' + created.body.guild.id;
    for (const bad of [emblem('Outra', 'EST'), emblem('Estiva', 'EST', [0, 12, 0, 0]), emblem('Estiva', 'EST', [0, 0, 7, 0]), emblem('Estiva', 'EST', [0, 0, 0, 5]), emblem('Estiva', 'EST', [0.5, 0, 0, 0])]) {
        assert.equal((await call('PATCH', path, { emblem: bad }, a.secret)).status, 400);
    }
    assert.equal((await call('PATCH', path, { emblem: null }, a.secret)).body.guild.emblem, null);
});

test('notifications are private and acknowledged per identity', async () => {
    const { call, player, env } = await service();
    const [a, b] = await Promise.all(['Chefe', 'Cabo'].map(player));
    const g = '/v1/guilds/' + (await call('POST', '/v1/guilds', { name: 'Estiva', tag: 'EST' }, a.secret)).body.guild.id;
    const lookup = (p, endpoint = 'inbox') => call('GET', '/v1/' + endpoint, null, p.secret);
    const ping = p => call('POST', '/v1/presence', { location: 'menu', availability: 1 }, p.secret);
    const sent = await call('POST', g + '/invites', { player: b.id }, a.secret);
    await call('POST', '/v1/guild-invites/' + sent.body.sent[0].id + '/accept', {}, b.secret);
    const [joined] = (await lookup(a)).body.events;
    assert.equal(joined.kind, 'joined');
    assert.deepEqual((await lookup(a, 'me')).body.events, [joined]);
    await call('POST', '/v1/inbox/ack', { ids: [joined.id] }, b.secret);
    assert.deepEqual((await lookup(a)).body.events, [joined]);
    const before = (await ping(a)).body.revision;
    assert.deepEqual((await call('POST', '/v1/inbox/ack', { ids: [joined.id] }, a.secret)).body.events, []);
    assert.notEqual((await ping(a)).body.revision, before);
    for (let i = 0; i < 32; i++) {
        await call('POST', g + '/members/' + b.id, { action: i % 2 ? 'demote' : 'promote' }, a.secret);
    }
    const events = (await lookup(b)).body.events;
    assert.equal(events.length, 30);
    assert.deepEqual(events.slice(0, 2).map(event => event.kind), ['demoted', 'promoted']);
    assert.equal((await env.DB.prepare('SELECT COUNT(*) AS n FROM inbox_events WHERE player_id=?').bind(b.id).first()).n, 30);
    env.clock += 7 * 86400;
    assert.deepEqual((await lookup(b)).body.events, []);
});

test('simultaneous leadership transfers leave one leader and one notification', async () => {
    const { call, env, player } = await service();
    const [a, b, c] = await Promise.all(['Chefe', 'Cabo', 'Novo'].map(player));
    const id = (await call('POST', '/v1/guilds', { name: 'Estiva', tag: 'EST', open: true }, a.secret)).body.guild.id;
    const path = '/v1/guilds/' + id;
    for (const member of [b, c]) await call('POST', path + '/join', {}, member.secret);
    const attempts = await Promise.all([b, c].map(p => call('POST', path + '/members/' + p.id, { action: 'transfer' }, a.secret)));
    assert.equal(attempts.filter(r => r.status === 200).length, 1);
    const { results } = await env.DB.prepare('SELECT id FROM players WHERE guild_id=? AND role=2').bind(id).all();
    assert.equal(results.length, 1);
    assert.notEqual(results[0].id, a.id);
    assert.deepEqual((await env.DB.prepare('SELECT player_id,kind FROM inbox_events').all()).results.map(e => [e.player_id, e.kind]),
        [[results[0].id, 'leader']]);
});

test('expulsion and demotion invalidate invitations by the former officer', async () => {
    const { call, player } = await service();
    const [a, b, c] = await Promise.all(['Chefe', 'Cabo', 'Novo'].map(player));
    const g = '/v1/guilds/' + (await call('POST', '/v1/guilds', { name: 'Estiva', tag: 'EST', open: true }, a.secret)).body.guild.id;
    await call('POST', g + '/join', {}, b.secret);
    const action = operation => call('POST', g + '/members/' + b.id, { action: operation }, a.secret);
    for (const revoke of ['demote', 'kick']) {
        assert.equal((await action('promote')).status, 200);
        const sent = await call('POST', g + '/invites', { player: c.id }, b.secret);
        assert.equal(sent.status, 201);
        assert.equal((await action(revoke)).status, 200);
        assert.deepEqual((await call('GET', '/v1/inbox', null, c.secret)).body.incoming, []);
        assert.equal((await call('POST', '/v1/guild-invites/' + sent.body.sent[0].id + '/accept', {}, c.secret)).status, 404);
    }
    assert.equal((await call('GET', '/v1/inbox', null, b.secret)).body.events[0].kind, 'kicked');
});

test('room presence is informational and only the squad leader can invite', async () => {
    const { call, player } = await service();
    const [a, b, c] = await Promise.all(['Chefe', 'Cabo', 'Novo'].map(player));
    const g = '/v1/guilds/' + (await call('POST', '/v1/guilds', { name: 'Estiva', tag: 'EST', open: true }, a.secret)).body.guild.id;
    for (const member of [b, c]) await call('POST', g + '/join', {}, member.secret);
    const publish = body => call('POST', '/v1/presence', { location: 'bay', profile: Civilian, availability: 1, ...body }, b.secret);
    assert.equal((await publish({ location: 'testzone' })).status, 200);
    assert.equal((await publish({ roomSize: 4 })).status, 400);
    assert.equal((await publish({ roomSize: 3 })).status, 200);
    const local = (await call('GET', '/v1/me', null, a.secret)).body.guild.members.find(m => m.id === b.id);
    assert.deepEqual([local.squad, local.side, local.size], [null, Civilian, 3]);
    assert.equal((await publish({})).status, 200);
    const sid = (await call('POST', '/v1/squads', { side: Civilian }, a.secret)).body.squad.id;
    const squad = '/v1/squads/' + sid;
    assert.equal((await call('POST', squad + '/invites', { player: b.id }, a.secret)).status, 200);
    assert.equal((await call('POST', squad + '/accept', {}, b.secret)).status, 200);
    assert.equal((await call('POST', squad + '/invites', { player: c.id }, b.secret)).status, 403);
});
