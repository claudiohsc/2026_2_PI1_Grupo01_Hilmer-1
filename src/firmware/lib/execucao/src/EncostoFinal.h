#pragma once

/// @file EncostoFinal.h
/// @brief Depois de chegar à célula objetivo, anda devagar até encostar na parede da frente.
///
/// A leitura do ToF frontal não chega a zero: com o robô encostado ela fica em cerca de 48 mm. Sem
/// parede perto (leitura longa), o robô não anda, para não sair da célula. O tempo e a falta de leitura
/// também encerram o movimento. Sem Arduino: roda igual no computador e na placa.

#include <stdint.h>

namespace micromouse {

struct ConfiguracaoEncosto {
  uint16_t paradaMm = 50;           ///< Leitura frontal com que o robô é considerado encostado.
  uint16_t paredeAteMm = 250;       ///< Só anda se a parede está até aqui (a da própria célula objetivo).
  uint32_t tempoMaximoMs = 2500;    ///< Teto do movimento.
  uint32_t semLeituraMaximoMs = 300;  ///< Sem leitura nova por esse tempo, para.
};

class EncostoFinal {
 public:
  explicit EncostoFinal(const ConfiguracaoEncosto& config = ConfiguracaoEncosto{}) : config_(config) {}

  void reiniciar() {
    tempoMs_ = 0;
    semLeituraMs_ = 0;
    viuParede_ = false;
    concluido_ = false;
  }

  /// Chame a cada ciclo da navegação, com o robô na célula objetivo.
  /// @param frenteMm Leitura nova do ToF frontal, ou nulo se não há leitura nova neste ciclo.
  /// @return `true` enquanto o robô deve andar para a frente. Depois do primeiro `false`, fica `false`.
  bool atualizar(const uint16_t* frenteMm, uint32_t dtMs) {
    if (concluido_) {
      return false;
    }
    tempoMs_ += dtMs;
    if (frenteMm != nullptr) {
      semLeituraMs_ = 0;
      if (*frenteMm <= config_.paradaMm || (!viuParede_ && *frenteMm > config_.paredeAteMm)) {
        concluido_ = true;
        return false;
      }
      viuParede_ = true;
    } else {
      semLeituraMs_ += dtMs;
    }
    if (tempoMs_ >= config_.tempoMaximoMs || semLeituraMs_ >= config_.semLeituraMaximoMs) {
      concluido_ = true;
      return false;
    }
    return viuParede_;
  }

  bool concluido() const { return concluido_; }

 private:
  ConfiguracaoEncosto config_;
  uint32_t tempoMs_ = 0;
  uint32_t semLeituraMs_ = 0;
  bool viuParede_ = false;
  bool concluido_ = false;
};

}  // namespace micromouse
