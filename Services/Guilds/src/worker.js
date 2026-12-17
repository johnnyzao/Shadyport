// Cloudflare Worker entry. Bindings: DB (D1) and the secret SIGNING_KEY (Ed25519 JWK).
import { handle } from './guilds.js';

export default {
    fetch(request, env) {
        return handle(request, env);
    },
};
