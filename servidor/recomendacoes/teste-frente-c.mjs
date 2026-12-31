// Testes de regressao da Frente C para o backend Cloudflare Workers + D1:
//  1) rotaFeed retorna 304 com CORS + cache-control: private, no-cache + etag
//  2) rotaReceber agrupa os dois SELECTs via env.DB.batch([...]) (1 round-trip)
//     e inclui CORS + cache-control no 304
//  3) verificarJwtNuvio cacheia CryptoKey importada por kid (1 importKey para N JWTs)
//  4) migracao-017-indice-evento-feed.sql cria o indice evento_pessoa_imdb_id
// Rodar com Node 22+: node --test servidor/recomendacoes/teste-frente-c.mjs
import assert from "node:assert/strict";
import { readFileSync, readdirSync } from "node:fs";
import { DatabaseSync } from "node:sqlite";
import test from "node:test";
import { rotaFeed } from "./src/social.js";

const NOW = 1800000000;

function abrirBanco(t) {
  const sqlite = new DatabaseSync(":memory:");
  t.after(() => sqlite.close());
  const arquivos = ["schema.sql", ...readdirSync(new URL(".", import.meta.url))
    .filter((x) => /^migracao-.*\.sql$/.test(x)).sort()];
  for (const arq of arquivos) {
    for (const cmd of readFileSync(new URL(arq, import.meta.url), "utf8").split(/;\s*\n/)) {
      const limpo = cmd.replace(/^\s*--.*$/gm, "").trim();
      if (!limpo) continue;
      try { sqlite.exec(limpo); } catch (e) { if (!/duplicate column/.test(String(e.message))) throw e; }
    }
  }
  return sqlite;
}

test("rotaFeed 304 inclui CORS, access-control-expose-headers e cache-control", async (t) => {
  const sqlite = abrirBanco(t);
  sqlite.prepare("INSERT INTO pessoa (id, nome, criado, visto, alcance) VALUES ('nuvio:a', 'A', ?, ?, 1)").run(NOW, NOW);
  sqlite.prepare("INSERT INTO pessoa (id, nome, criado, visto, alcance) VALUES ('nuvio:b', 'B', ?, ?, 1)").run(NOW, NOW);
  sqlite.prepare("INSERT INTO contato (a, b, criado, via) VALUES ('nuvio:a', 'nuvio:b', ?, 'codigo')").run(NOW);
  sqlite.prepare("INSERT INTO evento (pessoa, ev, imdb, midia, titulo, poster, temporada, episodio, pct, reacao, rec, criado) VALUES ('nuvio:b', 'fim', 'tt1', 'movie', 'Filme', '', 0, 0, 100, 0, 0, ?)").run(NOW);

  const DB = {
    prepare(sql) {
      const st = sqlite.prepare(sql);
      return { bind: (...v) => ({ all: async () => ({ results: st.all(...v) }), first: async () => st.get(...v) ?? null }) };
    },
  };
  const h = {
    agora: () => NOW,
    json: (d, status = 200, extra = {}) => new Response(JSON.stringify(d), { status, headers: extra }),
  };

  const r1 = await rotaFeed({ DB }, { id: "nuvio:a" }, new URL("https://w.test/v1/feed"),
    new Request("https://w.test/v1/feed"), h, async () => null);
  assert.equal(r1.status, 200);
  const etag = r1.headers.get("etag");
  assert.ok(etag);

  const r304 = await rotaFeed({ DB }, { id: "nuvio:a" }, new URL("https://w.test/v1/feed"),
    new Request("https://w.test/v1/feed", { headers: { "if-none-match": etag } }), h, async () => null);
  assert.equal(r304.status, 304);
  assert.equal(r304.headers.get("etag"), etag);
  assert.equal(r304.headers.get("access-control-allow-origin"), "*");
  assert.equal(r304.headers.get("access-control-expose-headers"), "etag");
  assert.equal(r304.headers.get("cache-control"), "private, no-cache");
});

test("rotaReceber usa env.DB.batch em 1 round-trip D1 e 304 traz CORS + cache-control", async (t) => {
  const sqlite = abrirBanco(t);
  sqlite.prepare("INSERT INTO pessoa (id, nome, criado, visto, alcance) VALUES ('nuvio:a', 'A', ?, ?, 1)").run(NOW, NOW);
  sqlite.prepare("INSERT INTO pessoa (id, nome, criado, visto, alcance) VALUES ('nuvio:b', 'B', ?, ?, 1)").run(NOW, NOW);
  sqlite.prepare("INSERT INTO rec (de, para, criado, imdb, tipo, titulo) VALUES ('nuvio:a', 'nuvio:b', ?, 'tt1', 'movie', 'Filme')").run(NOW);

  let batchCalls = 0;
  let allCalls = 0;
  const DB = {
    prepare(sql) {
      const st = sqlite.prepare(sql);
      return {
        bind: (...v) => ({
          _all: () => ({ results: st.all(...v) }),
          first: async () => st.get(...v) ?? null,
          all: async () => { allCalls++; return { results: st.all(...v) }; },
        }),
      };
    },
    async batch(cmds) {
      batchCalls++;
      return cmds.map((c) => c._all());
    },
  };

  const { rotaReceber } = await import("./src/index.js?frentec-rec=1");
  const r1 = await rotaReceber({ DB }, { id: "nuvio:b" }, new URL("https://w.test/v1/rec?desde=0"),
    new Request("https://w.test/v1/rec?desde=0"));
  assert.equal(r1.status, 200);
  assert.equal(batchCalls, 1, "os dois SELECTs devem rodar em 1 chamada env.DB.batch()");
  assert.equal(allCalls, 0, "nenhum .all() sequencial quando DB.batch retorna resultados D1");
  const body = await r1.json();
  assert.equal(body.itens.length, 1);

  const etag = r1.headers.get("etag");
  const r304 = await rotaReceber({ DB }, { id: "nuvio:b" }, new URL("https://w.test/v1/rec?desde=0"),
    new Request("https://w.test/v1/rec?desde=0", { headers: { "if-none-match": etag } }));
  assert.equal(r304.status, 304);
  assert.equal(r304.headers.get("access-control-allow-origin"), "*");
  assert.equal(r304.headers.get("cache-control"), "private, no-cache");
});

test("JWKS cacheia CryptoKey por kid: 15 JWTs importam a chave apenas 1 vez", async (t) => {
  const sqlite = abrirBanco(t);
  const { default: worker } = await import("./src/index.js?frentec-jwks=1");
  const par = await crypto.subtle.generateKey({ name: "ECDSA", namedCurve: "P-256" }, true, ["sign", "verify"]);
  const jwk = { ...await crypto.subtle.exportKey("jwk", par.publicKey), kid: "k-cache", alg: "ES256" };
  const b64 = (x) => Buffer.from(typeof x === "string" ? x : JSON.stringify(x)).toString("base64url");
  const assinar = async (payload) => {
    const txt = `${b64({ alg: "ES256", kid: "k-cache" })}.${b64(payload)}`;
    const sig = await crypto.subtle.sign({ name: "ECDSA", hash: "SHA-256" }, par.privateKey, new TextEncoder().encode(txt));
    return `${txt}.${Buffer.from(sig).toString("base64url")}`;
  };

  const stmt = (sql, args = []) => ({
    bind: (...a) => stmt(sql, a),
    first: async () => sqlite.prepare(sql).get(...args) ?? null,
    all: async () => ({ results: sqlite.prepare(sql).all(...args) }),
    run: async () => ({ meta: { changes: Number(sqlite.prepare(sql).run(...args).changes) } }),
  });
  const env = { DB: { prepare: stmt, batch: async (a) => Promise.all(a.map((s) => s.run())) }, SUPABASE_URL: "https://sb.test", SUPABASE_ANON_KEY: "anon" };

  let imports = 0;
  const origImport = crypto.subtle.importKey.bind(crypto.subtle);
  const origDate = Date.now;
  const origFetch = globalThis.fetch;
  crypto.subtle.importKey = async (...args) => { imports++; return origImport(...args); };
  Date.now = () => NOW * 1000;
  globalThis.fetch = async (u) => {
    if (String(u).includes("jwks")) return Response.json({ keys: [jwk] });
    return Response.json({ id: "u1", user_metadata: { name: "User" } });
  };
  t.after(() => { crypto.subtle.importKey = origImport; Date.now = origDate; globalThis.fetch = origFetch; });

  for (let i = 0; i < 15; i++) {
    const tk = await assinar({ sub: "u1", iat: NOW - 5, exp: NOW + 3600, jti: String(i) });
    const r = await worker.fetch(new Request("https://w.test/v1/eu", {
      method: "POST",
      headers: { authorization: `Bearer ${tk}`, "x-nuvio-auth": "nuvio" },
    }), env);
    assert.equal(r.status, 200);
  }
  assert.equal(imports, 1, "CryptoKey deve ser importada uma unica vez e reutilizada do cache por kid");
});

test("migracao-017 cria indice evento_pessoa_imdb_id usado pelo plano de consulta do feed", (t) => {
  const sqlite = abrirBanco(t);
  const idx = sqlite.prepare("SELECT name FROM sqlite_master WHERE type='index' AND name='evento_pessoa_imdb_id'").get();
  assert.ok(idx, "indice evento_pessoa_imdb_id deve existir apos as migracoes");
  const plan = sqlite.prepare(
    "EXPLAIN QUERY PLAN SELECT 1 FROM evento o WHERE o.pessoa = ? AND o.imdb = ? AND o.id < ? AND o.ev IN ('inicio', 'fim')"
  ).all("nuvio:a", "tt1", 100);
  assert.ok(plan.some((p) => String(p.detail).includes("evento_pessoa_imdb_id")),
    `plano deve usar evento_pessoa_imdb_id: ${JSON.stringify(plan)}`);
});
