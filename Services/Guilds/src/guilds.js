// Shadyport guild service. Plain web APIs only (Request, Response, crypto.subtle), so the same
// handler runs in a Cloudflare Worker with D1 and in the local Node service (local/server.mjs).
//
// env.DB           D1 database or the local adapter (prepare/bind/first/all/run, batch).
// env.SIGNING_KEY  Ed25519 private key as a JWK string. Signs the squad tickets.
// env.now()        Optional clock in seconds, for tests.

export const MAX_GUILD = 50;
export const MAX_SQUAD = 3;
export const ONLINE_SECONDS = 60;
export const INVITE_SECONDS = 600;
export const LAUNCH_SECONDS = 1800;
export const SQUAD_IDLE_SECONDS = 7200;
export const Thief = 0, Police = 1, Civilian = 2;
const GUILD_INVITE_SECONDS = 72 * 3600;
const DECLINED_SECONDS = 24 * 3600;
const REQUEST_SECONDS = 7 * 86400;
const IDENTITY_SECONDS = 60;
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

// The alias travels to the game server as ?ShadyportName=, which keeps 14 characters of [A-Za-z0-9_-].
export const validAlias = a => typeof a === 'string' && /^[A-Za-z0-9_-]{3,14}$/.test(a);
// Same rules as ShadyportGuildEmblem::ValidName and ValidTag, so the nametag can show any guild.
export const validGuildName = n => typeof n === 'string' && /^[A-Za-z0-9 '.-]{3,20}$/.test(n) && n.trim() === n;
export const validGuildTag = t => typeof t === 'string' && /^[A-Z]{3}$/.test(t);
// Emblem code from ShadyportGuildEmblem::Encode.
function validEmblem(code, name, tag) {
    if (typeof code !== 'string' || !/^CLA1\.[A-Za-z0-9_-]{1,200}$/.test(code)) return false;
    try {
        const encoded = code.slice(5);
        const bytes = Uint8Array.from(atob(encoded.replace(/-/g, '+').replace(/_/g, '/')), c => c.charCodeAt(0));
        if (b64url(bytes) !== encoded) return false;
        const parts = JSON.parse(new TextDecoder('utf-8', { fatal: true }).decode(bytes));
        return Array.isArray(parts) && parts.length === 6 && parts[4] === name && parts[5] === tag &&
            [7, 12, 7, 5].every((count, i) => Number.isInteger(parts[i]) && parts[i] >= 0 && parts[i] < count);
    } catch { return false; }
}
const validAddress = a => typeof a === 'string' && /^\d{1,3}(\.\d{1,3}){3}:\d{1,5}$/.test(a);

function json(status, body) {
    return new Response(JSON.stringify(body), {
        status,
        headers: { 'content-type': 'application/json; charset=utf-8', 'cache-control': 'no-store' },
    });
}

async function limit(env, key, max, seconds, now) {
    const done = await env.DB.prepare(`INSERT INTO rate (key,count,window_start) VALUES (?,1,?)
        ON CONFLICT(key) DO UPDATE SET count=CASE WHEN rate.window_start<=? THEN 1 ELSE rate.count+1 END,
        window_start=CASE WHEN rate.window_start<=? THEN excluded.window_start ELSE rate.window_start END
        WHERE rate.window_start<=? OR rate.count<?`).bind(key, now, now - seconds, now - seconds, now - seconds, max).run();
    if (!done.meta.changes) refuse(429, 'Too many requests. Wait a moment and try again.');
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
    return player;
}

async function readBody(request) {
    if (request.method !== 'POST' && request.method !== 'PATCH') return {};
    const text = await request.text();
    if (text.length > 2048) refuse(413, 'Request too large.');
    if (!text) return {};
    let body;
    try { body = JSON.parse(text); } catch { refuse(400, 'Invalid request.'); }
    if (!body || typeof body !== 'object' || Array.isArray(body)) refuse(400, 'Invalid request.');
    return body;
}

const validProfile = value => [Thief, Police, Civilian].includes(value);
const locations = ['menu', 'base', 'bay', 'wardrobe', 'testzone', 'lobby'];
const newSecret = () => b64url(crypto.getRandomValues(new Uint8Array(32)));
const playerById = (env, id) => env.DB.prepare('SELECT * FROM players WHERE id=?').bind(id).first();
const presenceOf = (env, id, now) => env.DB.prepare('SELECT * FROM presence WHERE player_id=? AND expires_at>?').bind(id, now).first();
const hasBlock = (env, a, b) => env.DB.prepare('SELECT 1 FROM blocks WHERE (from_id=? AND player_id=?) OR (from_id=? AND player_id=?)')
    .bind(a, b, b, a).first();

async function findPlayer(env, value) {
    if (typeof value !== 'string') return null;
    const match = /^([A-Za-z0-9_-]{3,14})#(\d{4})$/.exec(value.trim());
    if (match) return env.DB.prepare('SELECT * FROM players WHERE alias=? COLLATE NOCASE AND tag=? ORDER BY alias=? DESC LIMIT 1')
        .bind(match[1], match[2], match[1]).first();
    return playerById(env, value);
}

function eventAfterChange(env, player, kind, now) {
    return env.DB.prepare('INSERT INTO inbox_events (id,player_id,kind,created_at) SELECT ?,?,?,? WHERE changes()>0')
        .bind(randomId('e'), player, kind, now);
}

async function admit(env, guildId, target, now, authorized, inviter) {
    const update = env.DB.prepare(`UPDATE players SET guild_id=?,role=0,joined_at=?
        WHERE id=? AND guild_id IS NULL AND (SELECT COUNT(*) FROM players WHERE guild_id=?)<?
        AND EXISTS (SELECT 1 FROM guilds WHERE id=?) AND (${authorized.sql})`)
        .bind(guildId, now, target, guildId, MAX_GUILD, guildId, ...authorized.params);
    const [result] = inviter ? await env.DB.batch([update, eventAfterChange(env, inviter, 'joined', now)]) : [await update.run()];
    if (!result.meta.changes) refuse(409, 'This guild is full.');
    await clearApplications(env, target);
}

async function clearApplications(env, id) {
    await env.DB.batch([
        env.DB.prepare('DELETE FROM guild_invites WHERE player_id=? AND declined_until=0').bind(id),
        env.DB.prepare('DELETE FROM guild_requests WHERE player_id=?').bind(id),
    ]);
}

async function dissolveGuild(env, id) {
    await env.DB.batch([
        env.DB.prepare('DELETE FROM invites WHERE squad_id IN (SELECT id FROM squads WHERE guild_id=?)').bind(id),
        env.DB.prepare('DELETE FROM squad_members WHERE squad_id IN (SELECT id FROM squads WHERE guild_id=?)').bind(id),
        env.DB.prepare('DELETE FROM squads WHERE guild_id=?').bind(id),
        env.DB.prepare('DELETE FROM guild_invites WHERE guild_id=?').bind(id),
        env.DB.prepare('DELETE FROM guild_requests WHERE guild_id=?').bind(id),
        env.DB.prepare('UPDATE players SET guild_id=NULL,role=0,joined_at=0 WHERE guild_id=?').bind(id),
        env.DB.prepare('DELETE FROM guilds WHERE id=?').bind(id),
    ]);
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

async function leaveGuild(env, player, now, kicker) {
    if (!player.guild_id) refuse(409, 'You are not in a guild.');
    const leave = kicker
        ? env.DB.prepare(`UPDATE players SET guild_id=NULL,role=0,joined_at=0 WHERE id=? AND guild_id=?
            AND role<(SELECT role FROM players WHERE id=? AND guild_id=?)`).bind(player.id, player.guild_id, kicker.id, player.guild_id)
        : env.DB.prepare('UPDATE players SET guild_id=NULL,role=0,joined_at=0 WHERE id=? AND guild_id=?').bind(player.id, player.guild_id);
    const [left] = kicker ? await env.DB.batch([leave, eventAfterChange(env, player.id, 'kicked', now)]) : [await leave.run()];
    if (!left.meta.changes) refuse(409, 'Guild membership has changed.');
    await leaveSquad(env, player, now);
    await env.DB.prepare('DELETE FROM invites WHERE player_id=? OR from_id=?').bind(player.id, player.id).run();
    const next = await env.DB.prepare('SELECT id,role FROM players WHERE guild_id=? ORDER BY role DESC,joined_at,id LIMIT 1').bind(player.guild_id).first();
    if (!next) {
        await dissolveGuild(env, player.guild_id);
        return;
    }
    if (next.role !== Leader) await env.DB.batch([
        env.DB.prepare(`UPDATE players SET role=? WHERE id=? AND guild_id=?
            AND NOT EXISTS (SELECT 1 FROM players WHERE guild_id=? AND role=?)`).bind(Leader, next.id, player.guild_id, player.guild_id, Leader),
        eventAfterChange(env, next.id, 'leader', now),
    ]);
}

async function inbox(env, player, now) {
    const list = async (sql, ...params) => (await env.DB.prepare(sql).bind(...params).all()).results;
    const [incoming, sent, requests, blocked, events] = await Promise.all([
        list(`SELECT i.id,p.id AS player,g.name,g.tag,p.alias AS "from" FROM guild_invites i
            JOIN guilds g ON g.id=i.guild_id JOIN players p ON p.id=i.from_id
            WHERE i.player_id=? AND i.expires_at>? AND i.declined_until=0 AND p.guild_id=i.guild_id AND p.role>=1 ORDER BY i.id`, player.id, now),
        list(`SELECT i.id,p.id AS player,p.alias AS name,p.tag,s.alias AS "from" FROM guild_invites i
            JOIN players p ON p.id=i.player_id JOIN players s ON s.id=i.from_id
            WHERE i.guild_id=? AND i.expires_at>? AND i.declined_until=0 AND s.guild_id=i.guild_id AND s.role>=1 ORDER BY i.id`,
            player.role >= Officer ? player.guild_id : null, now),
        list(`SELECT p.id,p.id AS player,p.alias AS name,p.tag,p.alias AS "from" FROM guild_requests r
            JOIN players p ON p.id=r.player_id WHERE r.guild_id=? AND r.expires_at>?
            AND NOT EXISTS (SELECT 1 FROM blocks b WHERE (b.from_id=? AND b.player_id=p.id) OR (b.player_id=? AND b.from_id=p.id))
            ORDER BY p.id`, player.role >= Officer ? player.guild_id : null, now, player.id, player.id),
        list(`SELECT p.id,p.id AS player,p.alias AS name,p.tag,'' AS "from" FROM blocks b
            JOIN players p ON p.id=b.player_id WHERE b.from_id=? ORDER BY p.id`, player.id),
        list(`SELECT id,kind FROM inbox_events WHERE player_id=? AND created_at>?
            ORDER BY created_at DESC,rowid DESC LIMIT 30`, player.id, now - REQUEST_SECONDS),
    ]);
    return { incoming, sent, requests, blocked, events };
}

async function presenceRevision(env, player, own, now) {
    const rows = async statement => (await statement.all()).results;
    const squad = await squadOf(env, player.id);
    const queries = [
        player.guild_id && env.DB.prepare('SELECT id,name,tag,emblem,open FROM guilds WHERE id=?').bind(player.guild_id).first(),
        inbox(env, player, now),
        rows(env.DB.prepare(`SELECT i.squad_id,s.side,p.alias FROM invites i
            JOIN squads s ON s.id=i.squad_id JOIN players p ON p.id=i.from_id
            WHERE i.player_id=? AND i.expires_at>? AND s.updated_at>? ORDER BY i.squad_id`)
            .bind(player.id, now, now - SQUAD_IDLE_SECONDS)),
    ];
    if (squad && now - squad.updated_at < SQUAD_IDLE_SECONDS) {
        queries.push(
            { id: squad.id, side: squad.side, leader: squad.leader_id, launch: squad.launch_until > now ? squad.launch_until : null },
            rows(env.DB.prepare('SELECT player_id FROM squad_members WHERE squad_id=? ORDER BY player_id').bind(squad.id)),
            rows(env.DB.prepare('SELECT player_id FROM invites WHERE squad_id=? AND expires_at>? ORDER BY player_id').bind(squad.id, now)),
        );
    }
    return sha256(JSON.stringify([own, player.alias, player.role, await Promise.all(queries)]));
}

// Everything the guild page shows, in one answer.
async function state(env, player, now) {
    const me = { id: player.id, alias: player.alias, tag: player.tag };
    const mail = await inbox(env, player, now);
    if (!player.guild_id) return { me, guild: null, squad: null, invites: [], ...mail };
    const guild = await env.DB.prepare('SELECT id,name,tag,emblem,open FROM guilds WHERE id=?').bind(player.guild_id).first();
    if (!guild) return { me, guild: null, squad: null, invites: [], ...mail };
    const stale = env.DB.prepare('SELECT id FROM squads WHERE guild_id=? AND updated_at<=?').bind(player.guild_id, now - SQUAD_IDLE_SECONDS);
    const { results: expired } = await stale.all();
    if (expired.length) {
        await env.DB.batch([
            env.DB.prepare('DELETE FROM invites WHERE squad_id IN (SELECT id FROM squads WHERE guild_id=? AND updated_at<=?)').bind(player.guild_id, now - SQUAD_IDLE_SECONDS),
            env.DB.prepare('DELETE FROM squad_members WHERE squad_id IN (SELECT id FROM squads WHERE guild_id=? AND updated_at<=?)').bind(player.guild_id, now - SQUAD_IDLE_SECONDS),
            env.DB.prepare('DELETE FROM squads WHERE guild_id=? AND updated_at<=?').bind(player.guild_id, now - SQUAD_IDLE_SECONDS),
        ]);
    }
    const { results: members } = await env.DB.prepare(
        `SELECT p.id,p.alias,p.tag,p.role,m.squad_id,h.location,h.profile,h.availability,
         CASE WHEN r.size IS NOT NULL THEN h.profile ELSE s.side END AS side,
         COALESCE(r.size,(SELECT COUNT(*) FROM squad_members sm WHERE sm.squad_id=s.id)) AS size
         FROM players p LEFT JOIN squad_members m ON m.player_id=p.id
         LEFT JOIN squads s ON s.id=m.squad_id LEFT JOIN presence h ON h.player_id=p.id AND h.expires_at>?
         LEFT JOIN room_presence r ON r.player_id=h.player_id AND h.profile IS NOT NULL
         WHERE p.guild_id=? ORDER BY p.role DESC,p.joined_at,p.id`).bind(now, player.guild_id).all();
    const squad = await squadOf(env, player.id);
    let squadView = null;
    if (squad) {
        const launch = squad.launch_until > now ? { until: squad.launch_until } : null;
        const { results: pending } = await env.DB.prepare('SELECT player_id FROM invites WHERE squad_id=? AND expires_at>? ORDER BY player_id').bind(squad.id, now).all();
        squadView = {
            id: squad.id, side: squad.side, leader: squad.leader_id, launch,
            members: members.filter(m => m.squad_id === squad.id).map(m => m.id),
            pending: pending.map(p => p.player_id),
        };
    }
    const { results: invites } = await env.DB.prepare(
        `SELECT i.squad_id, i.from_id, s.side, p.alias FROM invites i JOIN squads s ON s.id=i.squad_id
         JOIN players p ON p.id=i.from_id WHERE i.player_id=? AND i.expires_at>? ORDER BY i.squad_id`).bind(player.id, now).all();
    return {
        me: { ...me, role: player.role },
        guild: {
            ...guild, open: !!guild.open, max: MAX_GUILD,
            members: members.map(m => ({
                id: m.id, alias: m.alias, tag: m.tag, role: m.role,
                online: m.location !== null, squad: m.squad_id || null,
                location: m.location ?? '', profile: m.profile, availability: m.availability ?? 0,
                side: m.side, size: m.size,
            })),
        },
        squad: squadView,
        invites: invites.map(i => ({ squad: i.squad_id, from: i.alias, side: i.side })),
        ...mail,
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
        if (!validAlias(alias)) refuse(400, 'Use 3 to 14 letters, numbers, _ or -.');
        const secret = newSecret();
        const id = randomId('p');
        for (let attempt = 0; attempt < 8; ++attempt) {
            const tag = String(1000 + (crypto.getRandomValues(new Uint16Array(1))[0] % 9000));
            const done = await env.DB.prepare('INSERT OR IGNORE INTO players (id,alias,tag,secret_hash,last_seen,created_at) VALUES (?,?,?,?,?,?)')
                .bind(id, alias, tag, await sha256(secret), now, now).run();
            if (done.meta.changes) return json(201, { id, alias, tag, secret });
        }
        refuse(409, 'That name is taken too often. Choose another.');
    }

    if (method === 'POST' && path === '/v1/identity/restore') {
        await limit(env, 'restore:' + ip, 10, 600, now);
        const { code } = await readBody(request);
        if (typeof code !== 'string' || !/^[A-Za-z0-9_-]{43}$/.test(code)) refuse(400, 'Invalid recovery code.');
        const hash = await sha256(code);
        const secret = newSecret();
        const restored = env.DB.prepare(`UPDATE players SET secret_hash=? WHERE id=(
            SELECT player_id FROM recovery WHERE code_hash=?) RETURNING id,alias,tag`)
            .bind(await sha256(secret), hash);
        // The code must be consumed in the same transaction as the credential rotation.
        const [used] = await env.DB.batch([
            restored,
            env.DB.prepare('DELETE FROM recovery WHERE code_hash=?').bind(hash),
        ]);
        if (!used.meta.changes) refuse(404, 'This recovery code is no longer valid.');
        return json(200, { ...used.results[0], secret });
    }

    const player = await authenticate(request, env, now);
    const body = await readBody(request);
    if (method === 'GET' && path === '/v1/me') return json(200, await state(env, player, now));
    if (method === 'GET' && path === '/v1/inbox') return json(200, await inbox(env, player, now));
    if (method === 'POST' && path === '/v1/inbox/ack') {
        const { ids } = body;
        if (!Array.isArray(ids) || ids.length > 30 || ids.some(id => typeof id !== 'string' || !/^e[a-z0-9]{12}$/.test(id))) {
            refuse(400, 'Invalid notification IDs.');
        }
        await env.DB.prepare('DELETE FROM inbox_events WHERE player_id=? AND id IN (SELECT value FROM json_each(?))')
            .bind(player.id, JSON.stringify(ids)).run();
        return json(200, await inbox(env, player, now));
    }

    if (method === 'POST' && path === '/v1/presence') {
        const { location, profile, availability, roomSize } = body;
        if (!locations.includes(location) || (profile != null && !validProfile(profile)) ||
            !Number.isInteger(availability) || availability < 0 || availability > 4 ||
            (roomSize !== undefined && (!Number.isInteger(roomSize) || roomSize < 0 || roomSize > MAX_SQUAD))) {
            refuse(400, 'Invalid presence.');
        }
        const publish = env.DB.prepare(`INSERT INTO presence (player_id,location,profile,availability,expires_at) VALUES (?,?,?,?,?)
            ON CONFLICT(player_id) DO UPDATE SET location=excluded.location,profile=excluded.profile,
            availability=excluded.availability,expires_at=excluded.expires_at`).bind(player.id, location, profile ?? null, availability, now + ONLINE_SECONDS);
        const room = roomSize === undefined || profile == null
            ? env.DB.prepare('DELETE FROM room_presence WHERE player_id=?').bind(player.id)
            : env.DB.prepare('INSERT INTO room_presence (player_id,size) VALUES (?,?) ON CONFLICT(player_id) DO UPDATE SET size=excluded.size')
                .bind(player.id, roomSize);
        await env.DB.batch([publish, room]);
        const squad = await squadOf(env, player.id);
        if (squad && profile != null && profile !== squad.side) await leaveSquad(env, player, now);
        const revision = await presenceRevision(env, player, [location, profile ?? null, availability, roomSize ?? null], now);
        return json(200, { revision });
    }

    if (method === 'POST' && path === '/v1/identity/ticket') {
        if (typeof body.challenge !== 'string' || !/^[a-fA-F0-9]{32}$/.test(body.challenge)) refuse(400, 'Invalid connection challenge.');
        const guild = player.guild_id && await env.DB.prepare('SELECT tag,emblem FROM guilds WHERE id=?').bind(player.guild_id).first();
        const ticket = await signTicket(env, { v: 2, id: player.id, alias: player.alias, tag: player.tag,
            g: guild ? player.guild_id : '', t: guild?.tag ?? '', m: guild?.emblem ?? '', c: body.challenge, e: now + IDENTITY_SECONDS });
        return json(200, { ticket });
    }

    if (method === 'POST' && path === '/v1/identity/recovery') {
        const code = newSecret();
        const issued = await env.DB.prepare(`INSERT INTO recovery (player_id,code_hash)
            SELECT id,? FROM players WHERE id=? AND secret_hash=?
            ON CONFLICT(player_id) DO UPDATE SET code_hash=excluded.code_hash`)
            .bind(await sha256(code), player.id, player.secret_hash).run();
        if (!issued.meta.changes) refuse(401, 'This identity is no longer valid.');
        return json(200, { code });
    }

    if (method === 'PATCH' && path === '/v1/players/me') {
        if (!validAlias(body.alias)) refuse(400, 'Use 3 to 14 letters, numbers, _ or -.');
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
        if (body.emblem !== undefined && !validEmblem(body.emblem, name, tag)) refuse(400, 'Invalid emblem.');
        const id = randomId('g');
        if (body.open !== undefined && typeof body.open !== 'boolean') refuse(400, 'Invalid guild visibility.');
        const [created] = await env.DB.batch([
            env.DB.prepare(`INSERT OR IGNORE INTO guilds (id,name,tag,emblem,open,created_at)
                SELECT ?,?,?,?,?,? WHERE EXISTS (SELECT 1 FROM players WHERE id=? AND guild_id IS NULL)`)
                .bind(id, name, tag, body.emblem ?? null, body.open === true ? 1 : 0, now, player.id),
            env.DB.prepare('UPDATE players SET guild_id=?,role=?,joined_at=? WHERE id=? AND EXISTS (SELECT 1 FROM guilds WHERE id=?)')
                .bind(id, Leader, now, player.id, id),
        ]);
        if (!created.meta.changes) refuse(409, 'That tag is taken. Choose another.');
        await clearApplications(env, player.id);
        return json(201, await state(env, { ...player, guild_id: id, role: Leader }, now));
    }

    let match;
    if (method === 'POST' && (match = /^\/v1\/guilds\/([a-z0-9]+)\/join$/.exec(path))) {
        if (player.guild_id) refuse(409, 'Leave your guild first.');
        const guild = await env.DB.prepare('SELECT * FROM guilds WHERE id=?').bind(match[1]).first();
        if (!guild) refuse(404, 'That guild no longer exists.');
        if (!guild.open) {
            await env.DB.prepare('DELETE FROM guild_requests WHERE player_id=? AND expires_at<=?').bind(player.id, now).run();
            const pending = await env.DB.prepare(`INSERT OR IGNORE INTO guild_requests (guild_id,player_id,expires_at)
                SELECT ?,?,? WHERE (SELECT COUNT(*) FROM guild_requests WHERE player_id=?)<5
                AND EXISTS (SELECT 1 FROM guilds WHERE id=? AND open=0)
                AND EXISTS (SELECT 1 FROM players WHERE id=? AND guild_id IS NULL)`)
                .bind(guild.id, player.id, now + REQUEST_SECONDS, player.id, guild.id, player.id).run();
            if (!pending.meta.changes && !await env.DB.prepare('SELECT 1 FROM guild_requests WHERE guild_id=? AND player_id=?').bind(guild.id, player.id).first()) {
                refuse(409, 'You have too many pending requests or the guild has changed.');
            }
            return json(202, await state(env, player, now));
        }
        await admit(env, guild.id, player.id, now, { sql: 'EXISTS (SELECT 1 FROM guilds WHERE id=? AND open=1)', params: [guild.id] });
        return json(200, await state(env, { ...player, guild_id: guild.id, role: Member }, now));
    }

    if ((method === 'PATCH' || method === 'DELETE') && (match = /^\/v1\/guilds\/([a-z0-9]+)$/.exec(path))) {
        if (player.guild_id !== match[1] || player.role !== Leader) refuse(403, 'Only the leader manages the guild settings.');
        if (method === 'DELETE') {
            await dissolveGuild(env, player.guild_id);
            return json(200, await state(env, { ...player, guild_id: null, role: Member }, now));
        }
        if (body.open !== undefined && typeof body.open !== 'boolean') refuse(400, 'Invalid guild visibility.');
        if (body.emblem != null) {
            const guild = await env.DB.prepare('SELECT name,tag FROM guilds WHERE id=?').bind(player.guild_id).first();
            if (!guild || !validEmblem(body.emblem, guild.name, guild.tag)) refuse(400, 'Invalid emblem.');
        }
        await env.DB.prepare('UPDATE guilds SET open=COALESCE(?,open),emblem=CASE WHEN ? THEN ? ELSE emblem END WHERE id=?')
            .bind(body.open === undefined ? null : Number(body.open), Number(Object.hasOwn(body, 'emblem')), body.emblem ?? null, player.guild_id).run();
        return json(200, await state(env, player, now));
    }

    if (method === 'POST' && (match = /^\/v1\/guilds\/([a-z0-9]+)\/invites$/.exec(path))) {
        if (player.guild_id !== match[1] || player.role < Officer) refuse(403, 'Only guild officers can invite players.');
        const target = await findPlayer(env, body.player);
        if (!target || target.id === player.id || await hasBlock(env, player.id, target.id)) refuse(404, 'That player is unavailable.');
        if (target.guild_id) refuse(409, 'That player already belongs to a guild.');
        await limit(env, 'invite:' + player.id, 10, 600, now);
        const done = await env.DB.prepare(`INSERT INTO guild_invites (id,guild_id,player_id,from_id,expires_at)
            SELECT ?,?,?,?,? WHERE EXISTS (SELECT 1 FROM players WHERE id=? AND guild_id=? AND role>=1)
            ON CONFLICT(guild_id,player_id) DO UPDATE SET id=excluded.id,from_id=excluded.from_id,expires_at=excluded.expires_at,declined_until=0
            WHERE guild_invites.declined_until<=? AND guild_invites.expires_at<=?`)
            .bind(randomId('i'), player.guild_id, target.id, player.id, now + GUILD_INVITE_SECONDS,
                player.id, player.guild_id, now, now).run();
        if (!done.meta.changes) refuse(409, 'An invitation is already pending or was recently declined.');
        return json(201, await state(env, player, now));
    }

    if ((match = /^\/v1\/guild-invites\/([a-z0-9]+)(?:\/(accept|decline))?$/.exec(path)) &&
        ((method === 'POST' && match[2]) || (method === 'DELETE' && !match[2]))) {
        const valid = `SELECT i.* FROM guild_invites i JOIN players p ON p.id=i.from_id
            WHERE i.id=? AND i.expires_at>? AND i.declined_until=0 AND p.guild_id=i.guild_id AND p.role>=1`;
        const invite = await env.DB.prepare(valid)
            .bind(match[1], now).first();
        if (!invite) refuse(404, 'This invitation has expired.');
        if (method === 'DELETE') {
            if (player.guild_id !== invite.guild_id || player.role < Officer) refuse(403, 'You cannot cancel this invitation.');
            await env.DB.prepare('DELETE FROM guild_invites WHERE id=? AND declined_until=0').bind(invite.id).run();
        } else {
            if (player.id !== invite.player_id || await hasBlock(env, player.id, invite.from_id)) refuse(404, 'This invitation has expired.');
            if (match[2] === 'decline') {
                await env.DB.prepare('UPDATE guild_invites SET expires_at=0,declined_until=? WHERE id=?')
                    .bind(now + DECLINED_SECONDS, invite.id).run();
            } else {
                if (player.guild_id) refuse(409, 'Leave your guild first.');
                await admit(env, invite.guild_id, player.id, now, {
                    sql: 'EXISTS (' + valid + ')',
                    params: [invite.id, now],
                }, invite.from_id);
            }
        }
        return json(200, await state(env, await playerById(env, player.id), now));
    }

    if (method === 'POST' && (match = /^\/v1\/guilds\/([a-z0-9]+)\/requests\/([a-z0-9]+)$/.exec(path))) {
        if (player.guild_id !== match[1] || player.role < Officer) refuse(403, 'Only guild officers can manage requests.');
        if (typeof body.accept !== 'boolean') refuse(400, 'Choose whether to accept the request.');
        const params = [match[1], match[2], now];
        const pending = 'guild_id=? AND player_id=? AND expires_at>?';
        if (await hasBlock(env, player.id, match[2]) || !await env.DB.prepare('SELECT 1 FROM guild_requests WHERE ' + pending).bind(...params).first()) {
            refuse(404, 'This request has expired.');
        }
        if (body.accept) await admit(env, match[1], match[2], now, { sql: 'EXISTS (SELECT 1 FROM guild_requests WHERE ' + pending + ')', params });
        else await env.DB.prepare('DELETE FROM guild_requests WHERE ' + pending).bind(...params).run();
        return json(200, await state(env, player, now));
    }

    if ((method === 'PUT' || method === 'DELETE') && (match = /^\/v1\/blocks\/([a-z0-9]+)$/.exec(path))) {
        const target = await playerById(env, match[1]);
        if (!target || target.id === player.id) refuse(404, 'That player is unavailable.');
        if (method === 'PUT') {
            const pair = [player.id, target.id, target.id, player.id];
            const pairMatch = '((from_id=? AND player_id=?) OR (from_id=? AND player_id=?))';
            await env.DB.batch([
                env.DB.prepare('INSERT OR IGNORE INTO blocks (from_id,player_id) VALUES (?,?)').bind(player.id, target.id),
                env.DB.prepare('DELETE FROM guild_invites WHERE declined_until=0 AND ' + pairMatch).bind(...pair),
                env.DB.prepare('DELETE FROM invites WHERE ' + pairMatch).bind(...pair),
            ]);
        } else {
            await env.DB.prepare('DELETE FROM blocks WHERE from_id=? AND player_id=?').bind(player.id, target.id).run();
        }
        return json(200, await state(env, player, now));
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
            await leaveGuild(env, target, now, player);
        } else if (action === 'promote' || action === 'demote') {
            if (player.role !== Leader) refuse(403, 'Only the leader changes ranks.');
            const role = action === 'promote' ? Officer : Member;
            await env.DB.batch([
                env.DB.prepare(`UPDATE players SET role=? WHERE id=? AND guild_id=? AND role<>?
                    AND EXISTS (SELECT 1 FROM players WHERE id=? AND guild_id=? AND role=?)`)
                    .bind(role, target.id, player.guild_id, role, player.id, player.guild_id, Leader),
                eventAfterChange(env, target.id, action === 'promote' ? 'promoted' : 'demoted', now),
            ]);
        } else if (action === 'transfer') {
            if (player.role !== Leader) refuse(403, 'Only the leader can hand over the guild.');
            const [changed] = await env.DB.batch([
                env.DB.prepare(`UPDATE players SET role=? WHERE id=? AND guild_id=?
                    AND EXISTS (SELECT 1 FROM players WHERE id=? AND guild_id=? AND role=?)`)
                    .bind(Leader, target.id, player.guild_id, player.id, player.guild_id, Leader),
                env.DB.prepare('UPDATE players SET role=? WHERE id=? AND changes()>0').bind(Officer, player.id),
                eventAfterChange(env, target.id, 'leader', now),
            ]);
            if (!changed.meta.changes) refuse(409, 'Guild membership has changed.');
            player.role = Officer;
        } else refuse(400, 'Unknown action.');
        return json(200, await state(env, player, now));
    }

    if (method === 'POST' && path === '/v1/squads') {
        if (!player.guild_id) refuse(409, 'Join a guild first.');
        if (!validProfile(body.side)) refuse(400, 'Invalid squad profile.');
        const presence = await presenceOf(env, player.id, now);
        if (presence?.profile != null && presence.profile !== body.side) refuse(409, 'Choose a squad with your current profile.');
        await leaveSquad(env, player, now);
        const id = randomId('s');
        await env.DB.batch([
            env.DB.prepare('INSERT INTO squads (id,guild_id,leader_id,side,updated_at) VALUES (?,?,?,?,?)').bind(id, player.guild_id, player.id, body.side, now),
            env.DB.prepare('INSERT INTO squad_members (player_id,squad_id,joined_at) VALUES (?,?,?)').bind(player.id, id, now),
            env.DB.prepare('DELETE FROM invites WHERE player_id=?').bind(player.id),
        ]);
        return json(201, await state(env, player, now));
    }

    if (method === 'GET' && (match = /^\/v1\/squads\/([a-z0-9]+)\/ticket$/.exec(path))) {
        const squad = await squadOf(env, player.id);
        if (squad?.id !== match[1] || squad.guild_id !== player.guild_id || squad.launch_until <= now || !squad.ticket) {
            refuse(404, 'No active launch for your squad.');
        }
        return json(200, { ticket: squad.ticket, address: squad.address, until: squad.launch_until });
    }

    if ((match = /^\/v1\/squads\/([a-z0-9]+)\/(invites|accept|decline|leave|launch)$/.exec(path)) && method === 'POST') {
        const squad = await env.DB.prepare('SELECT * FROM squads WHERE id=?').bind(match[1]).first();
        if (!squad || squad.guild_id !== player.guild_id || now - squad.updated_at >= SQUAD_IDLE_SECONDS) refuse(404, 'That squad no longer exists.');
        const mine = (await squadOf(env, player.id))?.id === squad.id;
        switch (match[2]) {
        case 'invites': {
            if (!mine || squad.leader_id !== player.id) refuse(403, 'Only the squad leader can invite players.');
            await limit(env, 'squad-invite:' + player.id, 6, 60, now);
            const target = await findPlayer(env, body.player);
            if (!target || target.id === player.id || target.guild_id !== player.guild_id || await hasBlock(env, player.id, target.id)) {
                refuse(404, 'That player is unavailable or is not in your guild.');
            }
            const presence = await presenceOf(env, target.id, now);
            if (presence?.profile != null && presence.profile !== squad.side) refuse(409, 'That player has a different profile.');
            if (await squadOf(env, target.id)) refuse(409, 'That player is already in a squad.');
            const done = await env.DB.prepare(`INSERT INTO invites (squad_id,player_id,from_id,expires_at) SELECT ?,?,?,?
                WHERE (SELECT COUNT(*) FROM squad_members WHERE squad_id=?)
                + (SELECT COUNT(*) FROM invites WHERE squad_id=? AND player_id<>? AND expires_at>?)<?
                ON CONFLICT(squad_id,player_id) DO UPDATE SET expires_at=excluded.expires_at,from_id=excluded.from_id`)
                .bind(squad.id, target.id, player.id, now + INVITE_SECONDS, squad.id, squad.id, target.id, now, MAX_SQUAD).run();
            if (!done.meta.changes) refuse(409, 'The squad is full.');
            break;
        }
        case 'accept': {
            const invite = await env.DB.prepare('SELECT * FROM invites WHERE squad_id=? AND player_id=? AND expires_at>?').bind(squad.id, player.id, now).first();
            if (!invite || await hasBlock(env, player.id, invite.from_id)) refuse(404, 'This invite has expired.');
            const presence = await presenceOf(env, player.id, now);
            if (presence?.profile != null && presence.profile !== squad.side) refuse(409, 'Choose a squad with your current profile.');
            if (await squadOf(env, player.id)) refuse(409, 'Leave your squad first.');
            const done = await env.DB.prepare(
                `INSERT OR IGNORE INTO squad_members (player_id,squad_id,joined_at) SELECT ?,?,?
                WHERE (SELECT COUNT(*) FROM squad_members WHERE squad_id=?)<?
                AND EXISTS (SELECT 1 FROM invites WHERE squad_id=? AND player_id=? AND expires_at>?)`)
                .bind(player.id, squad.id, now, squad.id, MAX_SQUAD, squad.id, player.id, now).run();
            if (!done.meta.changes) refuse(409, 'The squad is full.');
            await env.DB.prepare('DELETE FROM invites WHERE player_id=?').bind(player.id).run();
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
            if (!guild) refuse(404, 'That guild no longer exists.');
            const members = results.map(r => r.player_id);
            const ticket = await signTicket(env, { v: 1, s: squad.id, g: squad.guild_id, t: guild.tag, m: guild.emblem ?? '', d: squad.side, p: members, e: until });
            const published = await env.DB.prepare(`UPDATE squads SET address=?,ticket=?,launch_until=?,updated_at=?
                WHERE id=? AND leader_id=? AND (SELECT COUNT(*) FROM squad_members WHERE squad_id=?)=?
                AND NOT EXISTS (SELECT 1 FROM squad_members WHERE squad_id=? AND player_id NOT IN (SELECT value FROM json_each(?)))`)
                .bind(body.address, ticket, until, now, squad.id, player.id, squad.id, members.length, squad.id, JSON.stringify(members)).run();
            if (!published.meta.changes) refuse(409, 'The squad has changed. Start the visit again.');
            break;
        }
        }
        return json(200, await state(env, (await env.DB.prepare('SELECT * FROM players WHERE id=?').bind(player.id).first()), now));
    }

    refuse(404, 'Unknown request.');
}

const errorCodes = new Map([
    ['This guild is full.', 'guild_full'],
    ['The squad is full.', 'squad_full'],
    ['That tag is taken. Choose another.', 'tag_taken'],
    ['That player is unavailable.', 'player_unavailable'],
    ['That player is unavailable or is not in your guild.', 'player_unavailable'],
    ['Too many requests. Wait a moment and try again.', 'rate_limit'],
    ['An invitation is already pending or was recently declined.', 'invite_cooldown'],
    ['This invitation has expired.', 'invite_expired'],
    ['This invite has expired.', 'invite_expired'],
    ['This request has expired.', 'request_expired'],
    ['This recovery code is no longer valid.', 'invalid_recovery'],
    ['Invalid recovery code.', 'invalid_recovery'],
    ['That player already belongs to a guild.', 'has_guild'],
    ['That player is already in a squad.', 'has_squad'],
    ['That player has a different profile.', 'wrong_profile'],
    ['Choose a squad with your current profile.', 'wrong_profile'],
    ['No active launch for your squad.', 'no_launch'],
    ['The squad has changed. Start the visit again.', 'no_launch'],
    ['You have too many pending requests or the guild has changed.', 'request_limit'],
    ['This identity is not known to the guild service.', 'identity_unknown'],
    ['This identity is no longer valid.', 'identity_unknown'],
    ['Invalid emblem.', 'invalid_emblem'],
    ['That name is taken. Choose another.', 'name_taken'],
    ['That guild no longer exists.', 'guild_missing'],
    ['That squad no longer exists.', 'squad_missing'],
]);

export async function handle(request, env) {
    try {
        return await route(request, env);
    } catch (error) {
        if (error instanceof Refusal) {
            const code = errorCodes.get(error.message) || ('http_' + error.status);
            return json(error.status, { error: error.message, code });
        }
        console.error(error);
        return json(500, { error: 'The guild service failed. Try again.' });
    }
}
