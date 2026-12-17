-- Shadyport guilds. The same schema runs in Cloudflare D1 and in the local Node service.
CREATE TABLE IF NOT EXISTS players (
    id TEXT PRIMARY KEY,
    alias TEXT NOT NULL,
    tag TEXT NOT NULL,
    secret_hash TEXT NOT NULL UNIQUE,
    guild_id TEXT,
    role INTEGER NOT NULL DEFAULT 0, -- 0 member, 1 officer, 2 leader
    joined_at INTEGER NOT NULL DEFAULT 0,
    last_seen INTEGER NOT NULL DEFAULT 0,
    created_at INTEGER NOT NULL,
    UNIQUE (alias, tag)
);
CREATE INDEX IF NOT EXISTS players_guild ON players (guild_id);

CREATE TABLE IF NOT EXISTS guilds (
    id TEXT PRIMARY KEY,
    name TEXT NOT NULL,
    tag TEXT NOT NULL UNIQUE,
    emblem TEXT,
    open INTEGER NOT NULL DEFAULT 1,
    created_at INTEGER NOT NULL
);

CREATE TABLE IF NOT EXISTS squads (
    id TEXT PRIMARY KEY,
    guild_id TEXT NOT NULL,
    leader_id TEXT NOT NULL,
    side INTEGER NOT NULL, -- 0 thief, 1 police
    address TEXT,
    ticket TEXT,
    launch_until INTEGER NOT NULL DEFAULT 0,
    updated_at INTEGER NOT NULL
);

-- A player belongs to one squad at a time.
CREATE TABLE IF NOT EXISTS squad_members (
    player_id TEXT PRIMARY KEY,
    squad_id TEXT NOT NULL,
    joined_at INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS squad_members_squad ON squad_members (squad_id);

CREATE TABLE IF NOT EXISTS invites (
    squad_id TEXT NOT NULL,
    player_id TEXT NOT NULL,
    from_id TEXT NOT NULL,
    expires_at INTEGER NOT NULL,
    PRIMARY KEY (squad_id, player_id)
);

CREATE TABLE IF NOT EXISTS rate (
    key TEXT PRIMARY KEY,
    count INTEGER NOT NULL,
    window_start INTEGER NOT NULL
);
