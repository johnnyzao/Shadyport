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
    open INTEGER NOT NULL DEFAULT 0,
    created_at INTEGER NOT NULL
);

CREATE TABLE IF NOT EXISTS squads (
    id TEXT PRIMARY KEY,
    guild_id TEXT NOT NULL,
    leader_id TEXT NOT NULL,
    side INTEGER NOT NULL, -- 0 thief, 1 police, 2 civilian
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

CREATE TABLE IF NOT EXISTS presence (
    player_id TEXT PRIMARY KEY,
    location TEXT NOT NULL,
    profile INTEGER,
    availability INTEGER NOT NULL,
    expires_at INTEGER NOT NULL
);
CREATE TABLE IF NOT EXISTS room_presence (
    player_id TEXT PRIMARY KEY,
    size INTEGER NOT NULL
);
CREATE TABLE IF NOT EXISTS guild_invites (
    id TEXT PRIMARY KEY,
    guild_id TEXT NOT NULL,
    player_id TEXT NOT NULL,
    from_id TEXT NOT NULL,
    expires_at INTEGER NOT NULL,
    declined_until INTEGER NOT NULL DEFAULT 0,
    UNIQUE (guild_id, player_id)
);
CREATE INDEX IF NOT EXISTS guild_invites_player ON guild_invites (player_id);
CREATE TRIGGER IF NOT EXISTS revoke_guild_invites AFTER UPDATE OF guild_id,role ON players
WHEN OLD.guild_id IS NOT NULL AND (NEW.guild_id IS NOT OLD.guild_id OR (OLD.role>=1 AND NEW.role<1))
BEGIN
    DELETE FROM guild_invites WHERE from_id=OLD.id AND guild_id=OLD.guild_id AND declined_until=0;
END;
CREATE TABLE IF NOT EXISTS guild_requests (
    guild_id TEXT NOT NULL,
    player_id TEXT NOT NULL,
    expires_at INTEGER NOT NULL,
    PRIMARY KEY (guild_id, player_id)
);
CREATE INDEX IF NOT EXISTS guild_requests_player ON guild_requests (player_id);
CREATE TABLE IF NOT EXISTS blocks (
    from_id TEXT NOT NULL,
    player_id TEXT NOT NULL,
    PRIMARY KEY (from_id, player_id)
);
CREATE INDEX IF NOT EXISTS blocks_player ON blocks (player_id);
CREATE TABLE IF NOT EXISTS recovery (
    player_id TEXT PRIMARY KEY,
    code_hash TEXT NOT NULL UNIQUE
);

CREATE TABLE IF NOT EXISTS inbox_events (
    id TEXT NOT NULL UNIQUE,
    player_id TEXT NOT NULL,
    kind TEXT NOT NULL,
    created_at INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS inbox_events_player ON inbox_events (player_id,created_at);
CREATE TRIGGER IF NOT EXISTS limit_inbox_events AFTER INSERT ON inbox_events
BEGIN
    DELETE FROM inbox_events WHERE player_id=NEW.player_id AND (
        created_at<=NEW.created_at-604800 OR rowid IN (
            SELECT rowid FROM inbox_events WHERE player_id=NEW.player_id
            ORDER BY created_at DESC,rowid DESC LIMIT -1 OFFSET 30
        )
    );
END;
