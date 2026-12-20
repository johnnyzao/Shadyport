// The subset of the D1 API that the guild service uses, over Node's built-in SQLite.
import { DatabaseSync } from 'node:sqlite';
import { readFileSync } from 'node:fs';

class Statement {
    constructor(db, sql, params = []) { this.db = db; this.sql = sql; this.params = params; }
    bind(...params) { return new Statement(this.db, this.sql, params); }
    exec() {
        const statement = this.db.prepare(this.sql);
        if (statement.columns().length) {
            const results = statement.all(...this.params);
            return { success: true, results, meta: { changes: results.length } };
        }
        const result = statement.run(...this.params);
        return { success: true, meta: { changes: Number(result.changes) } };
    }
    async first() { return this.db.prepare(this.sql).get(...this.params) ?? null; }
    async all() { return { results: this.db.prepare(this.sql).all(...this.params), success: true }; }
    async run() { return this.exec(); }
}

export function openD1(file) {
    const db = new DatabaseSync(file);
    db.exec('PRAGMA journal_mode=WAL;');
    db.exec(readFileSync(new URL('../src/schema.sql', import.meta.url), 'utf8'));
    return {
        raw: db,
        prepare: sql => new Statement(db, sql),
        // D1 runs a batch as one transaction.
        async batch(statements) {
            db.exec('BEGIN');
            try {
                const results = statements.map(s => s.exec());
                db.exec('COMMIT');
                return results;
            } catch (error) {
                db.exec('ROLLBACK');
                throw error;
            }
        },
        close: () => db.close(),
    };
}
