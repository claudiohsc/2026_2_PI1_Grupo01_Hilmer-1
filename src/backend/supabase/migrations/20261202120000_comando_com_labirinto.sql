-- O operador pode escolher o labirinto (4x4, 8x4 ou 12x4) junto com o `iniciar`.
--
-- Sem o labirinto, nada muda: o robô larga com o modo em que foi gravado. Com ele, o robô passa à largada
-- fixa em (0, 0), virado para o Norte, no tamanho escolhido.

ALTER TABLE comandos_robo
    ADD COLUMN labirinto TEXT CHECK (labirinto IN ('4x4', '8x4', '12x4')),
    ADD CONSTRAINT comandos_robo_labirinto_so_no_iniciar CHECK (labirinto IS NULL OR comando = 'iniciar');

COMMENT ON COLUMN comandos_robo.labirinto IS 'Labirinto escolhido no iniciar; nulo mantém o do robô';

-- A assinatura antiga precisa sair: com o parâmetro opcional, as duas atenderiam a mesma chamada.
DROP FUNCTION public.enviar_comando_robo(TEXT);

CREATE FUNCTION public.enviar_comando_robo(p_comando TEXT, p_labirinto TEXT DEFAULT NULL)
RETURNS JSONB
LANGUAGE plpgsql
AS $$
DECLARE
    v_id BIGINT;
BEGIN
    IF p_comando IS NULL OR p_comando NOT IN ('iniciar', 'parar', 'zerar') THEN
        RAISE EXCEPTION 'comando_invalido' USING ERRCODE = 'P0001';
    END IF;
    IF p_labirinto IS NOT NULL AND (p_comando <> 'iniciar' OR p_labirinto NOT IN ('4x4', '8x4', '12x4')) THEN
        RAISE EXCEPTION 'comando_invalido' USING ERRCODE = 'P0001';
    END IF;
    IF p_comando = 'parar' THEN
        UPDATE comandos_robo SET entregue_em = now() WHERE entregue_em IS NULL;
    END IF;
    INSERT INTO comandos_robo (comando, labirinto) VALUES (p_comando, p_labirinto) RETURNING id INTO v_id;
    -- O campo `labirinto` só aparece quando há um.
    RETURN jsonb_build_object('id', v_id, 'comando', p_comando)
        || jsonb_strip_nulls(jsonb_build_object('labirinto', p_labirinto));
END;
$$;

CREATE OR REPLACE FUNCTION public.proximo_comando_robo(p_validade_segundos INT DEFAULT 30)
RETURNS JSONB
LANGUAGE plpgsql
AS $$
DECLARE
    v_id BIGINT;
    v_comando TEXT;
    v_labirinto TEXT;
BEGIN
    UPDATE comandos_robo
       SET entregue_em = now()
     WHERE id = (
        SELECT id FROM comandos_robo
         WHERE entregue_em IS NULL
           AND criado_em > now() - make_interval(secs => p_validade_segundos)
         ORDER BY (comando = 'parar') DESC, id
         LIMIT 1
         FOR UPDATE SKIP LOCKED
     )
    RETURNING id, comando, labirinto INTO v_id, v_comando, v_labirinto;
    RETURN jsonb_build_object('id', v_id, 'comando', v_comando)
        || jsonb_strip_nulls(jsonb_build_object('labirinto', v_labirinto));
END;
$$;

REVOKE ALL ON FUNCTION public.enviar_comando_robo(TEXT, TEXT) FROM PUBLIC, anon, authenticated;
GRANT EXECUTE ON FUNCTION public.enviar_comando_robo(TEXT, TEXT) TO service_role;
