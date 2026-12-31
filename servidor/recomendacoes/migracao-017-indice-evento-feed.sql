-- Indice composto para a subconsulta NOT EXISTS de rotaFeed (social.js):
--   SELECT 1 FROM evento o
--    WHERE o.pessoa = e.pessoa AND o.imdb = e.imdb AND o.id < e.id
--      AND o.ev IN ('inicio', 'fim')
-- Sem este indice, cada evento 'inicio' de serie varre todos os eventos da pessoa.
CREATE INDEX IF NOT EXISTS evento_pessoa_imdb_id ON evento(pessoa, imdb, id);
