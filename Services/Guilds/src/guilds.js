// Shadyport guild service. Plain web APIs only (Request, Response, crypto.subtle), so the same
// handler runs in a Cloudflare Worker with D1 and in the local Node service (local/server.mjs).
//
// env.DB           D1 database or the local adapter (prepare/bind/first/all/run, batch).
// env.SIGNING_KEY  Ed25519 private key as a JWK string. Signs the squad tickets.
// env.now()        Optional clock in seconds, for tests.

export const MAX_GUILD = 50;
export const MAX_SQUAD = 3;
export const ONLINE_SECONDS = 20;
export const INVITE_SECONDS = 600;
export const LAUNCH_SECONDS = 1800;
export const SQUAD_IDLE_SECONDS = 7200;
export const Thief = 0, Police = 1;
const Member = 0, Officer = 1, Leader = 2;

class Refusal extends Error {
    constructor(status, message) { super(message); this.status = status; }
}
const refuse = (status, message) => { throw new Refusal(status, message); };

const encoder = new TextEncoder();
export function b64url(bytes) {
    let text = '';
    for (const b of bytes) text += String.fromCharCode(b);
    return btoa(text).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '');
}
function randomId(prefix, length = 12) {
    const alphabet = 'abcdefghijkmnpqrstuvwxyz23456789';
    const bytes = crypto.getRandomValues(new Uint8Array(length));
    return prefix + Array.from(bytes, b => alphabet[b % alphabet.length]).join('');
}
async function sha256(text) {
    const digest = await crypto.subtle.digest('SHA-256', encoder.encode(text));
    return Array.from(new Uint8Array(digest), b => b.toString(16).padStart(2, '0')).join('');
}

// The alias travels to the game server as ?ShadyportName=, which keeps 10 characters of [A-Za-z0-9_-].
export const validAlias = a => typeof a === 'string' && /^[A-Za-z0-9_-]{3,10}$/.test(a);
// Same rules as ShadyportGuildEmblem::ValidName and ValidTag, so the nametag can show any guild.
export const validGuildName = n => typeof n === 'string' && /^[A-Za-z0-9 '.-]{3,20}$/.test(n) && n.trim() === n;
export const validGuildTag = t => typeof t === 'string' && /^[A-Z]{3}$/.test(t);
// Emblem code from ShadyportGuildEmblem::Encode.
const validEmblem = e => typeof e === 'string' && /^CLA1\.[A-Za-z0-9_-]{1,200}$/.test(e);
const validAddress = a => typeof a === 'string' && /^\d{1,3}(\.\d{1,3}){3}:\d{1,5}$/.test(a);

function json(status, body) {
    return new Response(JSON.stringify(body), {
        status,
        headers: { 'content-type': 'application/json; charset=utf-8', 'cache-control': 'no-store' },
    });
}

async function limit(env, key, max, seconds, now) {
    const row = await env.DB.prepare('SELECT count, window_start FROM rate WHERE key=?').bind(key).first();
    if (!row || now - row.window_start >= seconds) {
        await env.DB.prepare('INSERT INTO rate (key,count,window_start) VALUES (?,1,?) ON CONFLICT(key) DO UPDATE SET count=1, window_start=excluded.window_start')
            .bind(key, now).run();
        return;
    }
    if (row.count >= max) refuse(429, 'Too many requests. Wait a moment and try again.');
    await env.DB.prepare('UPDATE rate SET count=count+1 WHERE key=?').bind(key).run();
}

async function signer(env) {
    if (!env._signKey) {
        if (!env.SIGNING_KEY) refuse(500, 'The guild service has no signing key.');
        const jwk = JSON.parse(env.SIGNING_KEY);
        env._signKey = await crypto.subtle.importKey('jwk', { kty: jwk.kty, crv: jwk.crv, d: jwk.d, x: jwk.x }, { name: 'Ed25519' }, false, ['sign']);
        env._publicKey = jwk.x;
    }
    return env._signKey;
}

// Ticket: base64url(JSON payload) "." base64url(Ed25519 signature of the first part).
export async function signTicket(env, payload) {
    const body = b64url(encoder.encode(JSON.stringify(payload)));
    const signature = await crypto.subtle.sign({ name: 'Ed25519' }, await signer(env), encoder.encode(body));
    return body + '.' + b64url(new Uint8Array(signature));
}

async function authenticate(request, env, now) {
    const header = request.headers.get('authorization') || '';
    const match = /^Bearer ([A-Za-z0-9_-]{32,64})$/.exec(header);
    if (!match) refuse(401, 'Sign in to the guild service first.');
    const player = await env.DB.prepare('SELECT * FROM players WHERE secret_hash=?').bind(await sha256(match[1])).first();
    if (!player) refuse(401, 'This identity is not known to the guild service.');
    await limit(env, 'p:' + player.id, 240, 60, now);
    await env.DB.prepare('UPDATE players SET last_seen=? WHERE id=?').bind(now, player.id).run();
    player.last_seen = now;
    return player;
}

async function readBody(request) {
    if (request.method !== 'POST' && request.method !== 'PATCH') return {};
    const text = await request.text();
    if (text.length > 2048) refuse(413, 'Request too large.');
    if (!text) return {};
    try { return JSON.parse(text); } catch { refuse(400, 'Invalid request.'); }
}

async function squadOf(env, playerId) {
    return env.DB.prepare('SELECT s.* FROM squads s JOIN squad_members m ON m.squad_id=s.id WHERE m.player_id=?').bind(playerId).first();
}

async function dissolveIfEmpty(env, squadId) {
    const left = await env.DB.prepare('SELECT player_id FROM squad_members WHERE squad_id=? ORDER BY joined_at LIMIT 1').bind(squadId).first();
    if (!left) {
        await env.DB.batch([
            env.DB.prepare('DELETE FROM squads WHERE id=?').bind(squadId),
            env.DB.prepare('DELETE FROM invites WHERE squad_id=?').bind(squadId),
        ]);
        return;
    }
    // The leader went: the oldest member takes over and any launch is cancelled.
    await env.DB.prepare('UPDATE squads SET leader_id=CASE WHEN leader_id IN (SELECT player_id FROM squad_members WHERE squad_id=?) THEN leader_id ELSE ? END WHERE id=?')
        .bind(squadId, left.player_id, squadId).run();
}

async function leaveSquad(env, player, now) {
    const squad = await squadOf(env, player.id);
    if (!squad) return;
    await env.DB.prepare('DELETE FROM squad_members WHERE player_id=?').bind(player.id).run();
    await env.DB.prepare('UPDATE squads SET address=NULL, ticket=NULL, launch_until=0, updated_at=? WHERE id=?').bind(now, squad.id).run();
    await dissolveIfEmpty(env, squad.id);
}

async function leaveGuild(env, player, now) {
    if (!player.guild_id) refuse(409, 'You are not in a guild.');
    await leaveSquad(env, player, now);
    await env.DB.prepare('DELETE FROM invites WHERE player_id=? OR from_id=?').bind(player.id, player.id).run();
    await env.DB.prepare('UPDATE players SET guild_id=NULL, role=0, joined_at=0 WHERE id=?').bind(player.id).run();
    const next = await env.DB.prepare('SELECT id FROM players WHERE guild_id=? ORDER BY role DESC, joined_at LIMIT 1').bind(player.guild_id).first();
    if (!next) {
        await env.DB.prepare('DELETE FROM guilds WHERE id=?').bind(player.guild_id).run();
        return;
    }
    if (player.role === Leader) await env.DB.prepare('UPDATE players SET role=? WHERE id=?').bind(Leader, next.id).run();
}

// Everything the guild page shows, in one answer.
async function state(env, player, now) {
    const me = { id: player.id, alias: player.alias, tag: player.tag };
    if (!player.guild_id) return { me, guild: null, squad: null, invites: [] };
    await env.DB.prepare('DELETE FROM invites WHERE expires_at<?').bind(now).run();
    const guild = await env.DB.prepare('SELECT id,name,tag,emblem,open FROM guilds WHERE id=?').bind(player.guild_id).first();
    const { results: members } = await env.DB.prepare(
        `SELECT p.id, p.alias, p.tag, p.role, p.last_seen, m.squad_id FROM players p
         LEFT JOIN squad_members m ON m.player_id=p.id WHERE p.guild_id=? ORDER BY p.role DESC, p.joined_at`).bind(player.guild_id).all();
    let squad = await squadOf(env, player.id);
    if (squad && now - squad.updated_at > SQUAD_IDLE_SECONDS) {
        await leaveSquad(env, player, now);
        squad = null;
    }
    let squadView = null;
    if (squad) {
        const launch = squad.launch_until > now ? { address: squad.address, ticket: squad.ticket, until: squad.launch_until } : null;
        const { results: pending } = await env.DB.prepare('SELECT player_id FROM invites WHERE squad_id=?').bind(squad.id).all();
        squadView = {
            id: squad.id, side: squad.side, leader: squad.leader_id, launch,
            members: members.filter(m => m.squad_id === squad.id).map(m => m.id),
            pending: pending.map(p => p.player_id),
        };
    }
    const { results: invites } = await env.DB.prepare(
        `SELECT i.squad_id, i.from_id, s.side, p.alias FROM invites i JOIN squads s ON s.id=i.squad_id
         JOIN players p ON p.id=i.from_id WHERE i.player_id=?`).bind(player.id).all();
    return {
        me: { ...me, role: player.role },
        guild: {
            ...guild, open: !!guild.open, max: MAX_GUILD,
            members: members.map(m => ({
                id: m.id, alias: m.alias, tag: m.tag, role: m.role,
                online: now - m.last_seen <= ONLINE_SECONDS, squad: m.squad_id || null,
            })),
        },
        squad: squadView,
        invites: invites.map(i => ({ squad: i.squad_id, from: i.alias, side: i.side })),
    };
}

async function route(request, env) {
    const now = env.now ? env.now() : Math.floor(Date.now() / 1000);
    const url = new URL(request.url);
    const path = url.pathname.replace(/\/+$/, '');
    const method = request.method;
    const ip = request.headers.get('cf-connecting-ip') || request.headers.get('x-shadyport-peer') || 'local';

    if (method === 'GET' && path === '/v1/health') return json(200, { ok: true });
    if (method === 'GET' && path === '/v1/key') { await signer(env); return json(200, { ed25519: env._publicKey }); }

    if (method === 'POST' && path === '/v1/players') {
        await limit(env, 'reg:' + ip, 5, 3600, now);
        const { alias } = await readBody(request);
        if (!validAlias(alias)) refuse(400, 'Use 3 to 10 letters, numbers, _ or -.');
        const secret = b64url(crypto.getRandomValues(new Uint8Array(32)));
        const id = randomId('p');
        for (let attempt = 0; attempt < 8; ++attempt) {
            const tag = String(1000 + (crypto.getRandomValues(new Uint16Array(1))[0] % 9000));
            const done = await env.DB.prepare('INSERT OR IGNORE INTO players (id,alias,tag,secret_hash,last_seen,created_at) VALUES (?,?,?,?,?,?)')
                .bind(id, alias, tag, await sha256(secret), now, now).run();
            if (done.meta.changes) return json(201, { id, alias, tag, secret });
        }
        refuse(409, 'That name is taken too often. Choose another.');
    }

    const player = await authenticate(request, env, now);
    const body = await readBody(request);

    if (method === 'GET' && path === '/v1/me') return json(200, await state(env, player, now));

    if (method === 'PATCH' && path === '/v1/players/me') {
        if (!validAlias(body.alias)) refuse(400, 'Use 3 to 10 letters, numbers, _ or -.');
        const done = await env.DB.prepare('UPDATE OR IGNORE players SET alias=? WHERE id=?').bind(body.alias, player.id).run();
        if (!done.meta.changes) refuse(409, 'That name is taken. Choose another.');
        return json(200, await state(env, { ...player, alias: body.alias }, now));
    }

    if (method === 'GET' && path === '/v1/guilds') {
        const query = (url.searchParams.get('query') || '').slice(0, 20);
        const { results } = await env.DB.prepare(
            `SELECT g.id, g.name, g.tag, g.emblem, g.open, (SELECT COUNT(*) FROM players p WHERE p.guild_id=g.id) AS members
             FROM guilds g WHERE g.tag=? OR g.name LIKE ? ORDER BY members DESC LIMIT 20`).bind(query.toUpperCase(), '%' + query.replace(/[%_]/g, '') + '%').all();
        return json(200, { guilds: results.map(g => ({ ...g, open: !!g.open })) });
    }

    if (method === 'POST' && path === '/v1/guilds') {
        if (player.guild_id) refuse(409, 'Leave your guild first.');
        await limit(env, 'guild:' + player.id, 5, 3600, now);
        const name = typeof body.name === 'string' ? body.name.trim() : '';
        const tag = typeof body.tag === 'string' ? body.tag.trim().toUpperCase() : '';
        if (!validGuildName(name)) refuse(400, 'Guild names use 3 to 20 letters, numbers and spaces.');
        if (!validGuildTag(tag)) refuse(400, 'Tags use exactly three letters.');
        if (body.emblem !== undefined && !validEmblem(body.emblem)) refuse(400, 'Invalid emblem.');
        const id = randomId('g');
        const created = await env.DB.prepare('INSERT OR IGNORE INTO guilds (id,name,tag,emblem,open,created_at) VALUES (?,?,?,?,?,?)')
            .bind(id, name, tag, body.emblem ?? null, body.open === false ? 0 : 1, now).run();
        if (!created.meta.changes) refuse(409, 'That tag is taken. Choose another.');
        await env.DB.prepare('UPDATE players SET guild_id=?, role=?, joined_at=? WHERE id=?').bind(id, Leader, now, player.id).run();
        return json(201, await state(env, { ...player, guild_id: id, role: Leader }, now));
    }

    let match;
    if (method === 'POST' && (match = /^\/v1\/guilds\/([a-z0-9]+)\/join$/.exec(path))) {
        if (player.guild_id) refuse(409, 'Leave your guild first.');
        const guild = await env.DB.prepare('SELECT * FROM guilds WHERE id=?').bind(match[1]).first();
        if (!guild) refuse(404, 'That guild no longer exists.');
        if (!guild.open) refuse(403, 'This guild only accepts invited players.');
        // One statement, so two players cannot both take the fiftieth place.
        const done = await env.DB.prepare(
            'UPDATE players SET guild_id=?, role=0, joined_at=? WHERE id=? AND guild_id IS NULL AND (SELECT COUNT(*) FROM players WHERE guild_id=?)<?')
            .bind(guild.id, now, player.id, guild.id, MAX_GUILD).run();
        if (!done.meta.changes) refuse(409, 'This guild is full.');
        return json(200, await state(env, { ...player, guild_id: guild.id, role: Member }, now));
    }

    if (method === 'POST' && (match = /^\/v1\/guilds\/([a-z0-9]+)\/leave$/.exec(path))) {
        if (player.guild_id !== match[1]) refuse(409, 'You are not in this guild.');
        await leaveGuild(env, player, now);
        return json(200, await state(env, { ...player, guild_id: null, role: 0 }, now));
    }

    if (method === 'POST' && (match = /^\/v1\/guilds\/([a-z0-9]+)\/members\/([a-z0-9]+)$/.exec(path))) {
        if (player.guild_id !== match[1]) refuse(403, 'You are not in this guild.');
        const target = await env.DB.prepare('SELECT * FROM players WHERE id=? AND guild_id=?').bind(match[2], match[1]).first();
        if (!target || target.id === player.id) refuse(404, 'That player is not in your guild.');
        const action = body.action;
        if (action === 'kick') {
            if (player.role <= target.role) refuse(403, 'You cannot remove this member.');
            await leaveGuild(env, target, now);
        } else if (action === 'promote' || action === 'demote') {
            if (player.role !== Leader) refuse(403, 'Only the leader changes ranks.');
            await env.DB.prepare('UPDATE players SET role=? WHERE id=?').bind(action === 'promote' ? Officer : Member, target.id).run();
        } else if (action === 'transfer') {
            if (player.role !== Leader) refuse(403, 'Only the leader can hand over the guild.');
            await env.DB.batch([
                env.DB.prepare('UPDATE players SET role=? WHERE id=?').bind(Leader, target.id),
                env.DB.prepare('UPDATE players SET role=? WHERE id=?').bind(Officer, player.id),
            ]);
            player.role = Officer;
        } else refuse(400, 'Unknown action.');
        return json(200, await state(env, player, now));
    }

    if (method === 'POST' && path === '/v1/squads') {
        if (!player.guild_id) refuse(409, 'Join a guild first.');
        if (body.side !== Thief && body.side !== Police) refuse(400, 'Squads are thieves or police.');
        await leaveSquad(env, player, now);
        const id = randomId('s');
        await env.DB.batch([
            env.DB.prepare('INSERT INTO squads (id,guild_id,leader_id,side,updated_at) VALUES (?,?,?,?,?)').bind(id, player.guild_id, player.id, body.side, now),
            env.DB.prepare('INSERT INTO squad_members (player_id,squad_id,joined_at) VALUES (?,?,?)').bind(player.id, id, now),
            env.DB.prepare('DELETE FROM invites WHERE player_id=?').bind(player.id),
        ]);
        return json(201, await state(env, player, now));
    }

    if ((match = /^\/v1\/squads\/([a-z0-9]+)\/(invites|accept|decline|leave|launch)$/.exec(path)) && method === 'POST') {
        const squad = await env.DB.prepare('SELECT * FROM squads WHERE id=?').bind(match[1]).first();
        if (!squad || squad.guild_id !== player.guild_id) refuse(404, 'That squad no longer exists.');
        const mine = (await squadOf(env, player.id))?.id === squad.id;
        const count = async () => (await env.DB.prepare('SELECT COUNT(*) AS n FROM squad_members WHERE squad_id=?').bind(squad.id).first()).n;
        switch (match[2]) {
        case 'invites': {
            if (!mine) refuse(403, 'You are not in this squad.');
            const target = await env.DB.prepare('SELECT id FROM players WHERE id=? AND guild_id=?').bind(body.player, player.guild_id).first();
            if (!target || target.id === player.id) refuse(404, 'That player is not in your guild.');
            if (await squadOf(env, target.id)) refuse(409, 'That player is already in a squad.');
            const { n: pending } = await env.DB.prepare('SELECT COUNT(*) AS n FROM invites WHERE squad_id=? AND expires_at>=?').bind(squad.id, now).first();
            if (await count() + pending >= MAX_SQUAD) refuse(409, 'The squad is full.');
            await env.DB.prepare('INSERT INTO invites (squad_id,player_id,from_id,expires_at) VALUES (?,?,?,?) ON CONFLICT(squad_id,player_id) DO UPDATE SET expires_at=excluded.expires_at, from_id=excluded.from_id')
                .bind(squad.id, target.id, player.id, now + INVITE_SECONDS).run();
            break;
        }
        case 'accept': {
            const invite = await env.DB.prepare('SELECT * FROM invites WHERE squad_id=? AND player_id=? AND expires_at>=?').bind(squad.id, player.id, now).first();
            if (!invite) refuse(404, 'This invite has expired.');
            await leaveSquad(env, player, now);
            // Joining means playing the squad's side; the ticket carries it to the game server.
            const done = await env.DB.prepare(
                'INSERT INTO squad_members (player_id,squad_id,joined_at) SELECT ?,?,? WHERE (SELECT COUNT(*) FROM squad_members WHERE squad_id=?)<?')
                .bind(player.id, squad.id, now, squad.id, MAX_SQUAD).run();
            await env.DB.prepare('DELETE FROM invites WHERE player_id=?').bind(player.id).run();
            if (!done.meta.changes) refuse(409, 'The squad is full.');
            await env.DB.prepare('UPDATE squads SET address=NULL, ticket=NULL, launch_until=0, updated_at=? WHERE id=?').bind(now, squad.id).run();
            break;
        }
        case 'decline':
            await env.DB.prepare('DELETE FROM invites WHERE squad_id=? AND player_id=?').bind(squad.id, player.id).run();
            break;
        case 'leave':
            if (!mine) refuse(403, 'You are not in this squad.');
            await leaveSquad(env, player, now);
            break;
        case 'launch': {
            if (squad.leader_id !== player.id) refuse(403, 'Only the squad leader starts the visit.');
            if (!validAddress(body.address)) refuse(400, 'Use an IPv4 address with a port, such as 100.64.0.10:7777.');
            const { results } = await env.DB.prepare('SELECT player_id FROM squad_members WHERE squad_id=? ORDER BY joined_at').bind(squad.id).all();
            const until = now + LAUNCH_SECONDS;
            // Tag and emblem travel signed, so the room can show them on the nametags.
            const guild = await env.DB.prepare('SELECT tag, emblem FROM guilds WHERE id=?').bind(squad.guild_id).first();
            const ticket = await signTicket(env, { v: 1, s: squad.id, g: squad.guild_id, t: guild.tag, m: guild.emblem ?? '', d: squad.side, p: results.map(r => r.player_id), e: until });
            await env.DB.prepare('UPDATE squads SET address=?, ticket=?, launch_until=?, updated_at=? WHERE id=?').bind(body.address, ticket, until, now, squad.id).run();
            break;
        }
        }
        return json(200, await state(env, (await env.DB.prepare('SELECT * FROM players WHERE id=?').bind(player.id).first()), now));
    }

    refuse(404, 'Unknown request.');
}

export async function handle(request, env) {
    try {
        return await route(request, env);
    } catch (error) {
        if (error instanceof Refusal) return json(error.status, { error: error.message });
        console.error(error);
        return json(500, { error: 'The guild service failed. Try again.' });
    }
}
