/// Testes do `EncostoFinal`: o robô anda até encostar na parede da frente, depois de chegar ao objetivo.

#include <unity.h>

#include "EncostoFinal.h"

using namespace micromouse;

void setUp() {}
void tearDown() {}

void test_anda_ate_a_leitura_de_encostado() {
  EncostoFinal e;
  uint16_t frente = 145;  // parou no meio da última célula
  TEST_ASSERT_TRUE(e.atualizar(&frente, 10));
  frente = 80;
  TEST_ASSERT_TRUE(e.atualizar(&frente, 10));
  TEST_ASSERT_TRUE(e.atualizar(nullptr, 10));  // entre duas leituras, segue
  frente = 50;
  TEST_ASSERT_FALSE(e.atualizar(&frente, 10));
  TEST_ASSERT_TRUE(e.concluido());
  frente = 120;
  TEST_ASSERT_FALSE(e.atualizar(&frente, 10));  // não volta a andar
}

void test_sem_parede_perto_nao_anda() {
  EncostoFinal e;
  const uint16_t longe = 600;
  TEST_ASSERT_FALSE(e.atualizar(&longe, 10));
  TEST_ASSERT_TRUE(e.concluido());
}

void test_para_pelo_tempo_maximo() {
  EncostoFinal e;
  const uint16_t frente = 120;
  uint32_t andando = 0;
  while (e.atualizar(&frente, 10) && andando < 10000) {
    andando += 10;
  }
  TEST_ASSERT_LESS_OR_EQUAL_UINT32(2500, andando);
  TEST_ASSERT_TRUE(e.concluido());
}

void test_para_sem_leitura_e_reinicia() {
  EncostoFinal e;
  const uint16_t frente = 120;
  TEST_ASSERT_TRUE(e.atualizar(&frente, 10));
  for (int i = 0; i < 40; i++) {
    e.atualizar(nullptr, 10);
  }
  TEST_ASSERT_TRUE(e.concluido());
  e.reiniciar();
  TEST_ASSERT_TRUE(e.atualizar(&frente, 10));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_anda_ate_a_leitura_de_encostado);
  RUN_TEST(test_sem_parede_perto_nao_anda);
  RUN_TEST(test_para_pelo_tempo_maximo);
  RUN_TEST(test_para_sem_leitura_e_reinicia);
  return UNITY_END();
}
