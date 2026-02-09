# Fiscal Inteligente de Máquina - Sistema Embarcado

## 📋 Visão Geral
Este projeto implementa um sistema embarcado "fiscal" de máquinas que monitora e classifica o estado operacional em tempo real usando uma rede neural TensorFlow Lite Micro. O sistema analisa padrões de movimento do sensor MPU6050 para determinar se a máquina está em **repouso**, **trabalhando normalmente** ou **trabalhando anormalmente**.

## 🎯 Objetivos
- Desenvolver um sistema de monitoramento autônomo para máquinas industriais
- Implementar inferência de IA diretamente no microcontrolador (Raspberry Pi Pico)
- Criar um dataset específico para condições operacionais reais
- Classificar estados operacionais com baixo consumo de recursos
- Fornecer feedback visual imediato através de LEDs RGB


## 🔬 Dataset Personalizado
Foi criado um dataset específico para esta aplicação coletando dados do MPU6050 em três cenários:

### Características do Dataset:
- **Coleta real** dos sinais de aceleração (ax, ay, az)
- **Etiquetagem manual** dos estados operacionais
- **Normalização personalizada** baseada nas estatísticas do sensor específico
- **Janelas temporais** para capturar padrões de movimento

## Funcionalidades Implementadas

### 1. Aquisição de Dados
- Leitura do sensor **MPU6050 via I2C**
- Amostragem em **3 eixos de aceleração (X, Y, Z)**

### 2. Pré-processamento
Média móvel para suavização dos dados:
```c
for (int i = 0; i < N; i++) {
    ax_sum += ax_buf[i];
    ay_sum += ay_buf[i];
    az_sum += az_buf[i];
}
```

Normalização personalizada:
```c
float ax_n = (ax - mpu_means[0]) / mpu_stds[0];
float ay_n = (ay - mpu_means[1]) / mpu_stds[1];
float az_n = (az - mpu_means[2]) / mpu_stds[2];
```

### 3. Inferência em Tempo Real
- Modelo **quantizado INT8** para maior eficiência
- Inferência executada a cada **200 ms**
- **Baixo consumo de memória e processamento**

### 4. Sistema de Feedback e Monitoramento
- **Indicador visual RGB**:
  - 🔵 **LED Azul**: Máquina em repouso
  - 🟢 **LED Verde**: Trabalho normal
  - 🔴 **LED Vermelho**: Trabalho anômalo

- **Monitoramento em tempo real via serial**:
```c
// Exemplo de saída no console
printf("AX=%d AY=%d AZ=%d -> Classe = %d -> Trabalho anômalo\n", ax, ay, az, pred);
```
## 📊 Resultados
Após a aplicação de técnicas para redução de ruído nos dados do MPU6050, o sistema apresentou melhora na identificação do estado de repouso. A inclusão de filtragem simples nos sinais do acelerômetro reduziu falsos positivos de movimento quando o sensor estava estático.

O modelo TinyML continuou identificando corretamente os estados de movimento normal e anomalia, mantendo estabilidade na inferência em tempo real no microcontrolador.

De forma geral, o sistema tornou-se mais robusto a pequenas oscilações do sensor, melhorando a confiabilidade da classificação dos três modos de operação.

## 👥 Autores

- Aulo César  
- Leonardo Romão  
- Marcus Vinícius  
- Matheus Nepomuceno

**Mentor:** Auerê Veras  
**Data:** 10/02/2026
