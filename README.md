# AstroClicker

Clicador automático com painel completo e atalho global. Funciona no **Windows**, **macOS**, **Linux** e **Android**.

Defina o intervalo, o tipo de clique e a repetição, e inicie. No computador, o atalho padrão é **F6** para iniciar e parar.

## Recursos

- Intervalo em horas, minutos, segundos e milissegundos, com variação aleatória
- Clique simples, duplo (e longo no Android), botão esquerdo, direito ou meio
- **Sequência de cliques:** vários pontos em ordem, cada um com seu intervalo
- **Perfis salvos:** guarde e troque configurações com um toque
- **Parar sozinho** depois de X minutos e **iniciar em um horário** marcado
- **Atalho livre** no computador (qualquer tecla, padrão F6)
- Cliques por segundo e histórico das últimas sessões
- Bandeja do sistema (Windows) e notificação (Android)
- Aviso de versão nova, português e inglês, tema claro e escuro (Android e Mac/Linux)

## Baixar

Escolha o seu sistema. Os arquivos ficam sempre na versão mais recente da seção **Releases**.

| Seu sistema | Arquivo | Link |
| --- | --- | --- |
| Windows | `AstroClicker.exe` | [Baixar](https://github.com/walbrunid-AURA/AstroClick/releases/latest/download/AstroClicker.exe) |
| macOS (chip Apple, M1 ou mais novo) | `AstroClicker-macOS.zip` | [Baixar](https://github.com/walbrunid-AURA/AstroClick/releases/latest/download/AstroClicker-macOS.zip) |
| Linux | `AstroClicker-Linux.tar.gz` | [Baixar](https://github.com/walbrunid-AURA/AstroClick/releases/latest/download/AstroClicker-Linux.tar.gz) |
| Android | `AstroClicker.apk` | [Baixar](https://github.com/walbrunid-AURA/AstroClick/releases/latest/download/AstroClicker.apk) |

Nenhum deles precisa de Python. Todos os arquivos: [Releases](https://github.com/walbrunid-AURA/AstroClick/releases/latest).

## Como instalar

### Windows

1. Baixe o `AstroClicker.exe` e dê dois cliques.
2. Se aparecer "O Windows protegeu seu PC", clique em **Mais informações** e depois em **Executar assim mesmo**. O aviso aparece porque o programa não tem assinatura digital.
3. Aperte **F6** para iniciar e parar.

### macOS

1. Baixe o `AstroClicker-macOS.zip` e abra para extrair o `AstroClicker.app`.
2. Na primeira vez, clique com o botão direito no app, escolha **Abrir** e confirme. O app não tem assinatura da Apple.
3. Em **Ajustes do Sistema → Privacidade e Segurança**, libere o AstroClicker em **Acessibilidade** e **Monitoramento de Entrada**. Sem isso os cliques e o F6 não funcionam.

### Linux

1. Baixe o `AstroClicker-Linux.tar.gz` e extraia:

   ```
   tar -xzf AstroClicker-Linux.tar.gz
   ./AstroClicker
   ```

2. Funciona em sessões **X11**. No Wayland o sistema bloqueia mouse e teclado globais; escolha "Xorg" na tela de login.

### Android

1. Baixe o `AstroClicker.apk` no celular e abra o arquivo.
2. O **Google Play Protect** pode mostrar "O app foi bloqueado para proteger seu dispositivo". Isso acontece com apps de fora da Play Store que usam o serviço de Acessibilidade. Para instalar, desligue o Play Protect por um momento, e só faça isso com apps de fontes em que você confia:
   **Play Store → sua foto de perfil → Play Protect → engrenagem → desligue "Analisar apps com o Play Protect"**.
   Instale o APK e **ligue o Play Protect de novo** depois.
3. Abra o AstroClicker e toque em **Ativar o serviço de Acessibilidade**. Escolha AstroClicker na lista e ligue a chave.
4. Se aparecer **"Acesso negado ao app"**, é a proteção de configurações restritas do Android. Vá em **Configurações → Apps → Gerenciar apps → AstroClicker**, toque nos três pontos e escolha **Permitir configurações restritas**. Depois repita o passo 3.
5. Configure o intervalo e as opções no painel do app e toque em **INICIAR**. Um círculo azul aparece na tela: arraste até o ponto que quer tocar. Para parar, use o ⏸ do painel flutuante ou o botão **PARAR** do app.

O serviço de Acessibilidade só faz toques na tela e não lê o que você vê. Para desativar, desligue o AstroClicker em Configurações → Acessibilidade.

O APK é assinado com uma chave fixa (`android/astroclicker.keystore`), então as próximas versões instalam por cima desta sem precisar desinstalar. Quem instalou uma versão anterior precisa desinstalar uma vez.

## Avisos

- Jogos online com anticheat podem banir quem usa clicador automático. Confira as regras do jogo.
- Para parar na hora no computador, use o atalho ou jogue o mouse no canto superior esquerdo da tela.

## Código

- `windows/`: programa nativo em C (Win32).
- `mac_linux/`: versão em Python (tkinter + pynput), empacotada com PyInstaller.
- `android/`: app Android em Kotlin (serviço de Acessibilidade).
- `.github/workflows/build.yml`: gera todos os arquivos automaticamente a cada atualização.
