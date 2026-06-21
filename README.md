# NextLevel Loco Engine (Framework)

A high-performance C++20 game engine framework with SPH fluid simulation, thermodynamics, and anti-tamper protection. Built for DirectX 11, targeting 2011-era hardware.

---

## 🌐 Language Selection — Dil Seçimi — Выбор языка — 语言选择 — 言語選択 — 언어 선택 — Seleção de Idioma — Sélection de la langue — Sprachauswahl — Selección de idioma — Wybór języka — Вибір мови — भाषा चयन — Selezione della lingua — اختيار اللغة

- [🇹🇷 Türkçe](#türkçe)
- [🇬🇧 English](#english)
- [🇷🇺 Русский](#русский)
- [🇨🇳 中文](#中文)
- [🇯🇵 日本語](#日本語)
- [🇰🇷 한국어](#한국어)
- [🇵🇹 Português](#português)
- [🇫🇷 Français](#français)
- [🇩🇪 Deutsch](#deutsch)
- [🇪🇸 Español](#español)
- [🇵🇱 Polski](#polski)
- [🇺🇦 Українська](#українська)
- [🇮🇳 हिन्दी](#हिन्दी)
- [🇮🇹 Italiano](#italiano)
- [🇸🇦 العربية](#العربية)

---

# Türkçe

## ÖNEMLİ GELİŞTİRİCİ NOTU (Anti-Tamper & Koruma)

Bu proje, telif haklarını korumak amacıyla kodun ana dosyasına işlenmiş kriptografik bir zincirleme kilit mekanizması içermektedir. **Lisans dosyası silinirse veya oyun kodlarında lisansın bana ait olduğu değiştirilirse bu proje çöp oluyor, haberiniz olsun!** Karakterler veya bütünlük değiştirildiği an motorun fizik ve render çarkları kilitlenir, oyun donanıma zarar vermeden kendini güvenle kapatır.

## LİSANS VE ŞARTLAR (NextLevel Loco Attribution)

Bu motor **NextLevel Loco (Hakan)** tarafından geliştirilmiştir. Geliştiriciler ticari (paralı) veya ücretsiz oyunlarında **kazancın %100'ü kendilerinin olacak şekilde** motoru ücretsiz kullanabilirler. Tek şart, oyunun Yapımcılar/Credits kısmına şu ibarenin eklenmesidir:

> **"Oyun/Fizik Motoru: NextLevel Loco (https://x.com/legend_3225)"**

Detaylı lisans bilgisi için [`LICENSE.txt`](LICENSE.txt) dosyasına bakınız.

## MOTORUN ÖNE ÇIKAN ÖZELLİKLERİ

- 🚀 **Yüksek Performanslı SPH (Smoothed-Particle Hydrodynamics) Sıvı Simülasyonu** — Gerçekçi akışkan fiziği, üç faz (sıvı/buhar/buz) desteği, 65.000+ partikül
- 🌡️ **Gelişmiş Termodinamik ve Doğa Döngüsü Sistemi** — Isı transferi, buharlaşma, yoğunlaşma, donma ve erime mekanizmaları, gerçek zamanlı faz geçişleri
- 🖥️ **Modern C++20 Standartları ve Direct3D 11 Render Altyapısı** — SSE 4.1 hızlandırmalı matematik, cache-friendly sparse-set ECS, task-based thread pool, XAudio2 ses, XInput gamepad
- 🛡️ **Donanım Dostu Güvenli Anti-Tamper Koruma Ağları** — Kriptografik zincirleme hash doğrulama, 5 aşamalı self-destruct mekanizması
- 📦 **Single-Header SDK & CMake Install** — Tek `#include "engine/engine.hpp"` ile tüm modüllere erişim, profesyonel SDK dağıtımı

## NASIL KULLANILIR

1. **SDK'yi Kurun:** Motoru derleyin, ardından:
   ```
   cmake --install build --prefix install
   ```
   Bu işlem `include/engine/`, `lib/engine.lib` ve `cmake/EngineConfig.cmake` dosyalarını üretir.

2. **Projenize Dahil Edin:** CMakeLists.txt dosyanıza şunları ekleyin:
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **Kodunuzda:**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // Oyun mantığınız buraya
       });
       engine.run();
       return 0;
   }
   ```

4. **Derleyin:**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd projeniz
   cmake --build build --config Release
   ```

---

# English

## IMPORTANT DEVELOPER NOTE (Anti-Tamper & Protection)

This project contains a cryptographic chain-lock mechanism embedded into the core source code to protect copyright. **If the license file is deleted or if the license attribution is altered in the game code, this project becomes garbage — consider yourself warned!** The moment any character or integrity is changed, the physics and rendering engines lock up, and the game safely shuts itself down without damaging any hardware.

## LICENSE AND TERMS (NextLevel Loco Attribution)

This engine is developed by **NextLevel Loco (Hakan)**. Developers may use the engine for free in commercial (paid) or free games, **keeping 100% of the revenue**. The only requirement is to add the following credit in the game's Credits section:

> **"Game/Physics Engine: NextLevel Loco (https://x.com/legend_3225)"**

See [`LICENSE.txt`](LICENSE.txt) for full license details.

## KEY FEATURES

- 🚀 **High-Performance SPH (Smoothed-Particle Hydrodynamics) Fluid Simulation** — Realistic fluid physics, three phases (liquid/steam/ice), 65,000+ particles
- 🌡️ **Advanced Thermodynamics & Nature Cycle System** — Heat transfer, evaporation, condensation, freezing, melting; real-time phase transitions
- 🖥️ **Modern C++20 Standards & Direct3D 11 Render Pipeline** — SSE 4.1 accelerated math, cache-friendly sparse-set ECS, task-based thread pool, XAudio2 audio, XInput gamepad
- 🛡️ **Hardware-Friendly Secure Anti-Tamper Protection** — Cryptographic chain-hash verification, 5-stage safe self-destruct mechanism
- 📦 **Single-Header SDK & CMake Install** — All modules accessible via `#include "engine/engine.hpp"`, professional SDK distribution

## HOW TO USE

1. **Install the SDK:** Build the engine, then:
   ```
   cmake --install build --prefix install
   ```
   This produces `include/engine/`, `lib/engine.lib`, and `cmake/EngineConfig.cmake`.

2. **Include in your project:** Add to your CMakeLists.txt:
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **In your code:**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // Your game logic here
       });
       engine.run();
       return 0;
   }
   ```

4. **Build:**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd your-project
   cmake --build build --config Release
   ```

---

# Русский

## ВАЖНОЕ ПРИМЕЧАНИЕ ДЛЯ РАЗРАБОТЧИКОВ (Анти-взлом и Защита)

Этот проект содержит криптографический цепной механизм блокировки, встроенный в основной исходный код для защиты авторских прав. **Если файл лицензии будет удален или указание на лицензию будет изменено в коде игры, этот проект станет бесполезным — имейте в виду!** Как только любой символ или целостность будут изменены, механизмы физики и рендеринга заблокируются, и игра безопасно завершится, не повредив оборудование.

## ЛИЦЕНЗИЯ И УСЛОВИЯ (NextLevel Loco Attribution)

Этот движок разработан **NextLevel Loco (Hakan)**. Разработчики могут бесплатно использовать движок в коммерческих (платных) или бесплатных играх, **сохраняя 100% дохода**. Единственное требование — добавить следующее указание в раздел «Титры/Credits» игры:

> **"Игровой/Физический движок: NextLevel Loco (https://x.com/legend_3225)"**

Полная информация о лицензии в файле [`LICENSE.txt`](LICENSE.txt).

## КЛЮЧЕВЫЕ ОСОБЕННОСТИ

- 🚀 **Высокопроизводительная SPH-симуляция жидкости** — Реалистичная физика жидкости, три фазы (жидкость/пар/лед), 65 000+ частиц
- 🌡️ **Передовая термодинамика и система природного цикла** — Теплопередача, испарение, конденсация, замерзание, таяние; фазовые переходы в реальном времени
- 🖥️ **Современный C++20 и Direct3D 11** — SSE 4.1 ускоренная математика, кэш-дружественная ECS, thread pool, XAudio2, XInput
- 🛡️ **Безопасная анти-взломная защита** — Криптографическая цепная проверка хеша, 5-этапный механизм безопасного самоуничтожения
- 📦 **Single-Header SDK и CMake Install** — Все модули через `#include "engine/engine.hpp"`, профессиональное распространение SDK

## КАК ИСПОЛЬЗОВАТЬ

1. **Установите SDK:** Соберите движок, затем:
   ```
   cmake --install build --prefix install
   ```
   Это создаст `include/engine/`, `lib/engine.lib` и `cmake/EngineConfig.cmake`.

2. **Подключите в свой проект:** Добавьте в ваш CMakeLists.txt:
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **В вашем коде:**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // Ваша игровая логика здесь
       });
       engine.run();
       return 0;
   }
   ```

4. **Соберите:**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd ваш-проект
   cmake --build build --config Release
   ```

---

# 中文

## 重要开发者须知（防篡改与保护）

本项目在主源代码中嵌入了加密链锁机制以保护版权。**如果许可证文件被删除，或游戏代码中的许可归属被篡改，本项目将变得毫无用处——请知悉！** 任何字符或完整性一旦被更改，物理和渲染引擎将立即锁定，游戏将在不损坏硬件的情况下安全自毁。

## 许可与条款（NextLevel Loco 署名）

本引擎由 **NextLevel Loco (Hakan)** 开发。开发者可以在商业（付费）或免费游戏中免费使用本引擎，**保留100%的收益**。唯一要求是在游戏的制作人员/鸣谢部分添加以下声明：

> **"游戏/物理引擎：NextLevel Loco (https://x.com/legend_3225)"**

完整的许可信息请参阅 [`LICENSE.txt`](LICENSE.txt) 文件。

## 主要特性

- 🚀 **高性能SPH（平滑粒子流体动力学）流体模拟** — 逼真的流体物理，三相（液体/蒸汽/冰），65,000+粒子
- 🌡️ **先进的热力学与自然循环系统** — 热传导、蒸发、冷凝、冻结、融化；实时相变
- 🖥️ **现代C++20标准与Direct3D 11渲染管线** — SSE 4.1加速数学，缓存友好的稀疏集ECS，基于任务的线程池，XAudio2音频，XInput手柄
- 🛡️ **硬件友好的安全防篡改保护** — 加密链式哈希验证，5级安全自毁机制
- 📦 **单头文件SDK与CMake安装** — 通过 `#include "engine/engine.hpp"` 访问所有模块，专业SDK分发

## 如何使用

1. **安装 SDK：** 构建引擎，然后：
   ```
   cmake --install build --prefix install
   ```
   这将生成 `include/engine/`、`lib/engine.lib` 和 `cmake/EngineConfig.cmake`。

2. **包含到项目中：** 在您的 CMakeLists.txt 中添加：
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **在代码中：**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // 您的游戏逻辑在此
       });
       engine.run();
       return 0;
   }
   ```

4. **构建：**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd 您的项目
   cmake --build build --config Release
   ```

---

# 日本語

## 開発者向け重要注意事項（改ざん防止と保護）

このプロジェクトは、著作権を保護するためにコアソースコードに暗号化チェーンロック機構を組み込んでいます。**ライセンスファイルが削除されたり、ゲームコード内のライセンス表示が変更された場合、このプロジェクトは無価値になりますのでご注意ください！** 文字や整合性が変更された瞬間、物理およびレンダリングエンジンがロックされ、ゲームはハードウェアに損傷を与えることなく安全にシャットダウンします。

## ライセンスと条件（NextLevel Loco 表示）

本エンジンは **NextLevel Loco (Hakan)** によって開発されました。開発者は商用（有料）または無料ゲームで本エンジンを無料で使用でき、**収益の100%を保持**できます。唯一の要件は、ゲームのクレジット/スタッフロールに以下の表示を追加することです：

> **"ゲーム/物理エンジン: NextLevel Loco (https://x.com/legend_3225)"**

詳細なライセンス情報については [`LICENSE.txt`](LICENSE.txt) を参照してください。

## 主な機能

- 🚀 **高性能SPH（平滑粒子流体力学）流体シミュレーション** — リアルな流体物理、3相（液体/蒸気/氷）、65,000+粒子
- 🌡️ **高度な熱力学と自然循環システム** — 熱伝達、蒸発、凝縮、凍結、融解；リアルタイム相転移
- 🖥️ **モダンC++20標準とDirect3D 11レンダリングパイプライン** — SSE 4.1加速数学、キャッシュフレンドリなスパースセットECS、タスクベーススレッドプール、XAudio2、XInput
- 🛡️ **ハードウェアに優しい安全な改ざん防止保護** — 暗号化チェーンハッシュ検証、5段階の安全な自己破壊メカニズム
- 📦 **シングルヘッダーSDKとCMakeインストール** — `#include "engine/engine.hpp"` ですべてのモジュールにアクセス、プロフェッショナルなSDK配布

## 使用方法

1. **SDKをインストール：** エンジンをビルドし、次を実行：
   ```
   cmake --install build --prefix install
   ```
   `include/engine/`、`lib/engine.lib`、`cmake/EngineConfig.cmake` が生成されます。

2. **プロジェクトに組み込む：** CMakeLists.txt に追加：
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **コード内で：**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // ゲームロジックをここに
       });
       engine.run();
       return 0;
   }
   ```

4. **ビルド：**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd あなたのプロジェクト
   cmake --build build --config Release
   ```

---

# 한국어

## 개발자 중요 참고 사항 (위변조 방지 및 보호)

이 프로젝트는 저작권 보호를 위해 코어 소스 코드에 암호화 체인 잠금 메커니즘이 내장되어 있습니다. **라이선스 파일이 삭제되거나 게임 코드에서 라이선스 표시가 변경될 경우 이 프로젝트는 쓸모없게 됩니다 — 알아두십시오!** 문자가 무단 변경되거나 무결성이 훼손되는 순간 물리 및 렌더링 엔진이 잠기고, 게임은 하드웨어 손상 없이 안전하게 종료됩니다.

## 라이선스 및 이용 약관 (NextLevel Loco 저작자 표시)

본 엔진은 **NextLevel Loco (Hakan)** 이 개발했습니다. 개발자는 상용(유료) 또는 무료 게임에서 본 엔진을 무료로 사용할 수 있으며, **수익의 100%를 보유**할 수 있습니다. 유일한 요구 사항은 게임의 크레딧 섹션에 다음 표시를 추가하는 것입니다:

> **"게임/물리 엔진: NextLevel Loco (https://x.com/legend_3225)"**

전체 라이선스 정보는 [`LICENSE.txt`](LICENSE.txt) 파일을 참조하세요.

## 주요 기능

- 🚀 **고성능 SPH(매끄러운 입자 유체역학) 유체 시뮬레이션** — 사실적인 유체 물리, 3상(액체/증기/얼음), 65,000개 이상 입자
- 🌡️ **고급 열역학 및 자연 순환 시스템** — 열 전달, 증발, 응축, 결빙, 용융; 실시간 상전이
- 🖥️ **최신 C++20 표준 및 Direct3D 11 렌더 파이프라인** — SSE 4.1 가속 수학, 캐시 친화적 희소 집합 ECS, 작업 기반 스레드 풀, XAudio2 오디오, XInput 게임패드
- 🛡️ **하드웨어 친화적 보안 위변조 방지** — 암호화 체인 해시 검증, 5단계 안전한 자체 파괴 메커니즘
- 📦 **단일 헤더 SDK 및 CMake 설치** — `#include "engine/engine.hpp"`로 모든 모듈 접근, 전문 SDK 배포

## 사용 방법

1. **SDK 설치:** 엔진을 빌드한 후:
   ```
   cmake --install build --prefix install
   ```
   `include/engine/`, `lib/engine.lib`, `cmake/EngineConfig.cmake` 파일이 생성됩니다.

2. **프로젝트에 포함:** CMakeLists.txt에 추가:
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **코드에서:**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // 게임 로직을 여기에
       });
       engine.run();
       return 0;
   }
   ```

4. **빌드:**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd 귀하의-프로젝트
   cmake --build build --config Release
   ```

---

# Português

## NOTA IMPORTANTE PARA DESENVOLVEDORES (Antifraude e Proteção)

Este projeto contém um mecanismo criptográfico de bloqueio em cadeia embutido no código-fonte principal para proteger os direitos autorais. **Se o arquivo de licença for excluído ou se a atribuição da licença for alterada no código do jogo, este projeto se tornará inútil — esteja avisado!** No momento em que qualquer caractere ou integridade for alterado, os mecanismos de física e renderização serão bloqueados e o jogo será encerrado com segurança sem danificar o hardware.

## LICENÇA E TERMOS (Atribuição NextLevel Loco)

Este motor é desenvolvido por **NextLevel Loco (Hakan)**. Os desenvolvedores podem usar o motor gratuitamente em jogos comerciais (pagos) ou gratuitos, **mantendo 100% da receita**. O único requisito é adicionar o seguinte crédito na seção de Créditos do jogo:

> **"Motor de Jogo/Física: NextLevel Loco (https://x.com/legend_3225)"**

Consulte o arquivo [`LICENSE.txt`](LICENSE.txt) para obter detalhes completos da licença.

## PRINCIPAIS RECURSOS

- 🚀 **Simulação de Fluidos SPH de Alto Desempenho** — Física de fluidos realista, três fases (líquido/vapor/gelo), 65.000+ partículas
- 🌡️ **Termodinâmica Avançada e Sistema de Ciclo Natural** — Transferência de calor, evaporação, condensação, congelamento, fusão; transições de fase em tempo real
- 🖥️ **Padrões C++20 Modernos e Pipeline Direct3D 11** — Matemática acelerada SSE 4.1, ECS amigável ao cache, thread pool baseado em tarefas, áudio XAudio2, gamepad XInput
- 🛡️ **Proteção Antifraude Segura e Amigável ao Hardware** — Verificação criptográfica de hash em cadeia, mecanismo de autodestruição segura em 5 estágios
- 📦 **SDK de Cabeçalho Único e Instalação CMake** — Todos os módulos via `#include "engine/engine.hpp"`, distribuição profissional de SDK

## COMO USAR

1. **Instale o SDK:** Compile o motor, depois:
   ```
   cmake --install build --prefix install
   ```
   Isso produz `include/engine/`, `lib/engine.lib` e `cmake/EngineConfig.cmake`.

2. **Inclua no seu projeto:** Adicione ao seu CMakeLists.txt:
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **No seu código:**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // Sua lógica de jogo aqui
       });
       engine.run();
       return 0;
   }
   ```

4. **Compile:**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd seu-projeto
   cmake --build build --config Release
   ```

---

# Français

## NOTE IMPORTANTE AUX DÉVELOPPEURS (Anti-Altération et Protection)

Ce projet contient un mécanisme de verrouillage cryptographique en chaîne intégré dans le code source principal pour protéger les droits d'auteur. **Si le fichier de licence est supprimé ou si l'attribution de la licence est modifiée dans le code du jeu, ce projet deviendra inutilisable — tenez-vous pour informé !** Dès qu'un caractère ou l'intégrité est modifié, les moteurs physique et de rendu se verrouillent, et le jeu s'arrête en toute sécurité sans endommager le matériel.

## LICENCE ET CONDITIONS (Attribution NextLevel Loco)

Ce moteur est développé par **NextLevel Loco (Hakan)**. Les développeurs peuvent utiliser gratuitement ce moteur dans des jeux commerciaux (payants) ou gratuits, **en conservant 100% des revenus**. La seule condition est d'ajouter la mention suivante dans la section Crédits du jeu :

> **"Moteur de Jeu/Physique : NextLevel Loco (https://x.com/legend_3225)"**

Consultez le fichier [`LICENSE.txt`](LICENSE.txt) pour les détails complets de la licence.

## FONCTIONNALITÉS PRINCIPALES

- 🚀 **Simulation de Fluides SPH Haute Performance** — Physique de fluides réaliste, trois phases (liquide/vapeur/glace), 65 000+ particules
- 🌡️ **Thermodynamique Avancée et Système de Cycle Naturel** — Transfert de chaleur, évaporation, condensation, congélation, fusion ; transitions de phase en temps réel
- 🖥️ **C++20 Moderne et Pipeline Direct3D 11** — Mathématiques accélérées SSE 4.1, ECS optimisé pour le cache, pool de threads, audio XAudio2, manette XInput
- 🛡️ **Protection Anti-Altération Sûre** — Vérification cryptographique de hachage en chaîne, mécanisme d'autodestruction sécurisé en 5 étapes
- 📦 **SDK à En-tête Unique et Installation CMake** — Tous les modules via `#include "engine/engine.hpp"`, distribution professionnelle du SDK

## COMMENT UTILISER

1. **Installez le SDK :** Compilez le moteur, puis :
   ```
   cmake --install build --prefix install
   ```
   Cela produit `include/engine/`, `lib/engine.lib` et `cmake/EngineConfig.cmake`.

2. **Incluez dans votre projet :** Ajoutez à votre CMakeLists.txt :
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **Dans votre code :**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // Votre logique de jeu ici
       });
       engine.run();
       return 0;
   }
   ```

4. **Compilez :**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd votre-projet
   cmake --build build --config Release
   ```

---

# Deutsch

## WICHTIGER HINWEIS FÜR ENTWICKLER (Anti-Manipulation & Schutz)

Dieses Projekt enthält einen kryptografischen Kettenverriegelungsmechanismus, der in den Quellcode eingebettet ist, um das Urheberrecht zu schützen. **Wenn die Lizenzdatei gelöscht oder die Lizenzangabe im Spielcode geändert wird, wird dieses Projekt unbrauchbar — seien Sie gewarnt!** Sobald ein Zeichen oder die Integrität verändert wird, sperren die Physik- und Rendering-Engines, und das Spiel fährt sich sicher herunter, ohne die Hardware zu beschädigen.

## LIZENZ UND BEDINGUNGEN (NextLevel Loco Namensnennung)

Diese Engine wurde von **NextLevel Loco (Hakan)** entwickelt. Entwickler können die Engine kostenlos in kommerziellen (kostenpflichtigen) oder kostenlosen Spielen nutzen und **behalten 100% der Einnahmen**. Die einzige Voraussetzung ist, den folgenden Hinweis im Abspann/Credits des Spiels anzugeben:

> **"Spiel-/Physik-Engine: NextLevel Loco (https://x.com/legend_3225)"**

Vollständige Lizenzdetails finden Sie in der Datei [`LICENSE.txt`](LICENSE.txt).

## HAUPTMERKMALE

- 🚀 **Hochleistungs-SPH-Fluidsimulation** — Realistische Fluidphysik, drei Phasen (Flüssigkeit/Dampf/Eis), 65.000+ Partikel
- 🌡️ **Fortschrittliche Thermodynamik & Naturkreislaufsystem** — Wärmeübertragung, Verdunstung, Kondensation, Gefrieren, Schmelzen; Echtzeit-Phasenübergänge
- 🖥️ **Moderne C++20 Standards & Direct3D 11 Pipeline** — SSE 4.1-beschleunigte Mathematik, cache-freundliches ECS, aufgabenbasierter Thread-Pool, XAudio2, XInput Gamepad
- 🛡️ **Hardware-schonender Anti-Manipulations-Schutz** — Kryptografische Ketten-Hash-Verifikation, 5-stufiger sicherer Selbstzerstörungsmechanismus
- 📦 **Single-Header SDK & CMake Installation** — Alle Module via `#include "engine/engine.hpp"`, professionelle SDK-Verteilung

## VERWENDUNG

1. **SDK installieren:** Bauen Sie die Engine, dann:
   ```
   cmake --install build --prefix install
   ```
   Dies erzeugt `include/engine/`, `lib/engine.lib` und `cmake/EngineConfig.cmake`.

2. **In Ihr Projekt einbinden:** Fügen Sie zu Ihrer CMakeLists.txt hinzu:
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **In Ihrem Code:**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // Ihre Spiellogik hier
       });
       engine.run();
       return 0;
   }
   ```

4. **Bauen:**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd ihr-projekt
   cmake --build build --config Release
   ```

---

# Español

## NOTA IMPORTANTE PARA DESARROLLADORES (Protección Antimanipulación)

Este proyecto contiene un mecanismo de bloqueo criptográfico en cadena incrustado en el código fuente principal para proteger los derechos de autor. **Si el archivo de licencia se elimina o si la atribución de la licencia se modifica en el código del juego, este proyecto se vuelve inútil — ¡que quede claro!** En el momento en que se altere cualquier carácter o la integridad, los motores de física y renderizado se bloquean y el juego se apaga de forma segura sin dañar el hardware.

## LICENCIA Y TÉRMINOS (Atribución NextLevel Loco)

Este motor es desarrollado por **NextLevel Loco (Hakan)**. Los desarrolladores pueden usar el motor de forma gratuita en juegos comerciales (de pago) o gratuitos, **conservando el 100% de los ingresos**. El único requisito es agregar el siguiente crédito en la sección de Créditos del juego:

> **"Motor de Juego/Física: NextLevel Loco (https://x.com/legend_3225)"**

Consulte el archivo [`LICENSE.txt`](LICENSE.txt) para obtener todos los detalles de la licencia.

## CARACTERÍSTICAS PRINCIPALES

- 🚀 **Simulación de Fluidos SPH de Alto Rendimiento** — Física de fluidos realista, tres fases (líquido/vapor/hielo), más de 65.000 partículas
- 🌡️ **Termodinámica Avanzada y Sistema de Ciclo Natural** — Transferencia de calor, evaporación, condensación, congelación, fusión; transiciones de fase en tiempo real
- 🖥️ **Estándares Modernos C++20 y Pipeline Direct3D 11** — Matemáticas aceleradas SSE 4.1, ECS amigable con la caché, grupo de subprocesos basado en tareas, audio XAudio2, gamepad XInput
- 🛡️ **Protección Antimanipulación Segura** — Verificación criptográfica de hash en cadena, mecanismo de autodestrucción segura de 5 etapas
- 📦 **SDK de Encabezado Único e Instalación CMake** — Todos los módulos mediante `#include "engine/engine.hpp"`, distribución profesional de SDK

## CÓMO USAR

1. **Instale el SDK:** Compile el motor, luego:
   ```
   cmake --install build --prefix install
   ```
   Esto produce `include/engine/`, `lib/engine.lib` y `cmake/EngineConfig.cmake`.

2. **Incluya en su proyecto:** Agregue a su CMakeLists.txt:
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **En su código:**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // Su lógica de juego aquí
       });
       engine.run();
       return 0;
   }
   ```

4. **Compile:**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd su-proyecto
   cmake --build build --config Release
   ```

---

# Polski

## WAŻNA UWAGA DLA PROGRAMISTÓW (Ochrona Anty-Manipulacyjna)

Ten projekt zawiera kryptograficzny mechanizm blokady łańcuchowej wbudowany w główny kod źródłowy w celu ochrony praw autorskich. **Jeśli plik licencji zostanie usunięty lub informacja o licencji zostanie zmieniona w kodzie gry, ten projekt stanie się bezużyteczny — miejcie to na uwadze!** W momencie zmiany jakiegokolwiek znaku lub integralności, silniki fizyki i renderowania zablokują się, a gra bezpiecznie się wyłączy bez uszkadzania sprzętu.

## LICENCJA I WARUNKI (Uznanie autorstwa NextLevel Loco)

Ten silnik jest opracowany przez **NextLevel Loco (Hakan)**. Programiści mogą korzystać z silnika za darmo w komercyjnych (płatnych) lub darmowych grach, **zachowując 100% przychodów**. Jedynym wymogiem jest dodanie następującej informacji w sekcji Napisy/Credits gry:

> **"Silnik Gry/Fizyki: NextLevel Loco (https://x.com/legend_3225)"**

Szczegółowe informacje o licencji znajdują się w pliku [`LICENSE.txt`](LICENSE.txt).

## NAJWAŻNIEJSZE FUNKCJE

- 🚀 **Wysokowydajna symulacja płynów SPH** — Realistyczna fizyka płynów, trzy fazy (ciecz/para/lód), 65 000+ cząsteczek
- 🌡️ **Zaawansowana termodynamika i system cyklu przyrodniczego** — Przenoszenie ciepła, parowanie, skraplanie, zamarzanie, topnienie; przemiany fazowe w czasie rzeczywistym
- 🖥️ **Nowoczesne standardy C++20 i potok Direct3D 11** — Matematyka przyspieszona SSE 4.1, przyjazny dla pamięci podręcznej ECS, pula wątków oparta na zadaniach, audio XAudio2, gamepad XInput
- 🛡️ **Bezpieczna ochrona anty-manipulacyjna** — Kryptograficzna weryfikacja hasha łańcuchowego, 5-etapowy mechanizm bezpiecznego samozniszczenia
- 📦 **SDK z pojedynczym nagłówkiem i instalacja CMake** — Wszystkie moduły przez `#include "engine/engine.hpp"`, profesjonalna dystrybucja SDK

## JAK UŻYWAĆ

1. **Zainstaluj SDK:** Zbuduj silnik, a następnie:
   ```
   cmake --install build --prefix install
   ```
   To tworzy `include/engine/`, `lib/engine.lib` oraz `cmake/EngineConfig.cmake`.

2. **Dołącz do projektu:** Dodaj do swojego CMakeLists.txt:
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **W swoim kodzie:**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // Twoja logika gry tutaj
       });
       engine.run();
       return 0;
   }
   ```

4. **Zbuduj:**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd twój-projekt
   cmake --build build --config Release
   ```

---

# Українська

## ВАЖЛИВА ПРИМІТКА ДЛЯ РОЗРОБНИКІВ (Антивзлом та Захист)

Цей проект містить криптографічний ланцюговий механізм блокування, вбудований в основний вихідний код для захисту авторських прав. **Якщо файл ліцензії буде видалено або якщо атрибуція ліцензії буде змінена в коді гри, цей проект стане непридатним — майте на увазі!** Як тільки будь-який символ або цілісність буде змінено, механізми фізики та рендерингу заблокуються, і гра безпечно завершиться без пошкодження обладнання.

## ЛІЦЕНЗІЯ ТА УМОВИ (Атрибуція NextLevel Loco)

Цей рушій розроблено **NextLevel Loco (Hakan)**. Розробники можуть безкоштовно використовувати рушій у комерційних (платних) або безкоштовних іграх, **зберігаючи 100% доходу**. Єдина вимога — додати наступне зазначення в розділі «Титри/Credits» гри:

> **"Ігровий/Фізичний рушій: NextLevel Loco (https://x.com/legend_3225)"**

Повна інформація про ліцензію у файлі [`LICENSE.txt`](LICENSE.txt).

## КЛЮЧОВІ ОСОБЛИВОСТІ

- 🚀 **Високопродуктивна SPH-симуляція рідини** — Реалістична фізика рідини, три фази (рідина/пара/лід), 65 000+ частинок
- 🌡️ **Передова термодинаміка та система природного циклу** — Теплопередача, випаровування, конденсація, замерзання, танення; фазові переходи в реальному часі
- 🖥️ **Сучасний C++20 та Direct3D 11** — SSE 4.1 прискорена математика, кеш-дружня ECS, пул потоків на основі завдань, аудіо XAudio2, геймпад XInput
- 🛡️ **Безпечний антивзломний захист** — Криптографічна ланцюгова перевірка хешу, 5-етапний механізм безпечного самознищення
- 📦 **Single-Header SDK та CMake Install** — Всі модулі через `#include "engine/engine.hpp"`, професійне розповсюдження SDK

## ЯК ВИКОРИСТОВУВАТИ

1. **Встановіть SDK:** Зберіть рушій, потім:
   ```
   cmake --install build --prefix install
   ```
   Це створює `include/engine/`, `lib/engine.lib` та `cmake/EngineConfig.cmake`.

2. **Додайте до свого проекту:** Додайте у ваш CMakeLists.txt:
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **У вашому коді:**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // Ваша ігрова логіка тут
       });
       engine.run();
       return 0;
   }
   ```

4. **Зберіть:**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd ваш-проект
   cmake --build build --config Release
   ```

---

# हिन्दी

## डेवलपर्स के लिए महत्वपूर्ण सूचना (एंटी-टैम्पर और सुरक्षा)

इस प्रोजेक्ट में कॉपीराइट सुरक्षा के लिए मुख्य स्रोत कोड में एक क्रिप्टोग्राफ़िक चेन-लॉक तंत्र एम्बेडेड है। **यदि लाइसेंस फ़ाइल हटा दी जाती है या गेम कोड में लाइसेंस विशेषता बदल दी जाती है, तो यह प्रोजेक्ट बेकार हो जाएगा — सावधान रहें!** जिस क्षण कोई वर्ण या अखंडता बदली जाती है, भौतिकी और रेंडरिंग इंजन लॉक हो जाते हैं, और गेम हार्डवेयर को नुकसान पहुँचाए बिना सुरक्षित रूप से बंद हो जाता है।

## लाइसेंस और शर्तें (NextLevel Loco श्रेय)

यह इंजन **NextLevel Loco (Hakan)** द्वारा विकसित किया गया है। डेवलपर वाणिज्यिक (भुगतान) या मुफ्त गेम में इस इंजन का मुफ्त उपयोग कर सकते हैं, **100% राजस्व अपने पास रखते हुए**। एकमात्र शर्त गेम के क्रेडिट अनुभाग में निम्नलिखित श्रेय जोड़ना है:

> **"गेम/भौतिकी इंजन: NextLevel Loco (https://x.com/legend_3225)"**

पूर्ण लाइसेंस विवरण के लिए [`LICENSE.txt`](LICENSE.txt) फ़ाइल देखें।

## प्रमुख विशेषताएं

- 🚀 **उच्च प्रदर्शन SPH (स्मूथेड-पार्टिकल हाइड्रोडायनामिक्स) द्रव सिमुलेशन** — यथार्थवादी द्रव भौतिकी, तीन चरण (तरल/भाप/बर्फ), 65,000+ कण
- 🌡️ **उन्नत ऊष्मागतिकी और प्राकृतिक चक्र प्रणाली** — ऊष्मा स्थानांतरण, वाष्पीकरण, संघनन, हिमीकरण, पिघलना; रीयल-टाइम चरण संक्रमण
- 🖥️ **आधुनिक C++20 मानक और Direct3D 11 रेंडर पाइपलाइन** — SSE 4.1 त्वरित गणित, कैश-अनुकूल स्पार्स-सेट ECS, कार्य-आधारित थ्रेड पूल, XAudio2 ऑडियो, XInput गेमपैड
- 🛡️ **हार्डवेयर-अनुकूल सुरक्षित एंटी-टैम्पर सुरक्षा** — क्रिप्टोग्राफ़िक चेन-हैश सत्यापन, 5-चरण सुरक्षित आत्म-विनाश तंत्र
- 📦 **सिंगल-हेडर SDK और CMake इंस्टॉल** — `#include "engine/engine.hpp"` के माध्यम से सभी मॉड्यूल तक पहुंच, पेशेवर SDK वितरण

## उपयोग कैसे करें

1. **SDK स्थापित करें:** इंजन बनाएँ, फिर:
   ```
   cmake --install build --prefix install
   ```
   इससे `include/engine/`, `lib/engine.lib` और `cmake/EngineConfig.cmake` उत्पन्न होते हैं।

2. **अपने प्रोजेक्ट में शामिल करें:** अपने CMakeLists.txt में जोड़ें:
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **अपने कोड में:**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // आपका गेम लॉजिक यहाँ
       });
       engine.run();
       return 0;
   }
   ```

4. **बनाएँ:**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd आपका-प्रोजेक्ट
   cmake --build build --config Release
   ```

---

# Italiano

## NOTA IMPORTANTE PER GLI SVILUPPATORI (Protezione Anti-Manomissione)

Questo progetto contiene un meccanismo di blocco crittografico a catena incorporato nel codice sorgente principale per proteggere i diritti d'autore. **Se il file di licenza viene eliminato o se l'attribuzione della licenza viene modificata nel codice del gioco, questo progetto diventerà inutilizzabile — siate avvertiti!** Nel momento in cui un qualsiasi carattere o l'integrità viene modificata, i motori fisici e di rendering si bloccano e il gioco si spegne in modo sicuro senza danneggiare l'hardware.

## LICENZA E TERMINI (Attribuzione NextLevel Loco)

Questo motore è sviluppato da **NextLevel Loco (Hakan)**. Gli sviluppatori possono utilizzare gratuitamente il motore in giochi commerciali (a pagamento) o gratuiti, **trattenendo il 100% delle entrate**. L'unico requisito è aggiungere il seguente credito nella sezione Crediti del gioco:

> **"Motore di Gioco/Fisica: NextLevel Loco (https://x.com/legend_3225)"**

Consultare il file [`LICENSE.txt`](LICENSE.txt) per i dettagli completi della licenza.

## CARATTERISTICHE PRINCIPALI

- 🚀 **Simulazione di Fluidi SPH ad Alte Prestazioni** — Fisica dei fluidi realistica, tre fasi (liquido/vapore/ghiaccio), 65.000+ particelle
- 🌡️ **Termodinamica Avanzata e Sistema del Ciclo Naturale** — Trasferimento di calore, evaporazione, condensazione, congelamento, fusione; transizioni di fase in tempo reale
- 🖥️ **Moderni Standard C++20 e Pipeline Direct3D 11** — Matematica accelerata SSE 4.1, ECS cache-friendly, pool di thread basato su attività, audio XAudio2, gamepad XInput
- 🛡️ **Protezione Anti-Manomissione Sicura** — Verifica crittografica di hash a catena, meccanismo di autodistruzione sicura a 5 stadi
- 📦 **SDK a Singolo Header e Installazione CMake** — Tutti i moduli tramite `#include "engine/engine.hpp"`, distribuzione professionale dell'SDK

## COME USARE

1. **Installa l'SDK:** Compila il motore, quindi:
   ```
   cmake --install build --prefix install
   ```
   Questo produce `include/engine/`, `lib/engine.lib` e `cmake/EngineConfig.cmake`.

2. **Includi nel tuo progetto:** Aggiungi al tuo CMakeLists.txt:
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **Nel tuo codice:**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // La tua logica di gioco qui
       });
       engine.run();
       return 0;
   }
   ```

4. **Compila:**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd tuo-progetto
   cmake --build build --config Release
   ```

---

# العربية

## ملاحظة هامة للمطورين (مكافحة العبث والحماية)

يحتوي هذا المشروع على آلية قفل متسلسل تشفيري مدمجة في الكود المصدري الأساسي لحماية حقوق النشر. **إذا تم حذف ملف الترخيص أو تم تغيير نسب الترخيص في كود اللعبة، فإن هذا المشروع سيصبح عديم الفائدة — فاعلموا ذلك!** في اللحظة التي يتم فيها تغيير أي حرف أو سلامة الكود، يتم قفل محركات الفيزياء والعرض، وتغلق اللعبة نفسها بأمان دون الإضرار بالأجهزة.

## الترخيص والشروط (نسبة NextLevel Loco)

هذا المحرك تم تطويره بواسطة **NextLevel Loco (Hakan)**. يمكن للمطورين استخدام المحرك مجانًا في الألعاب التجارية (المدفوعة) أو المجانية، **مع الاحتفاظ بنسبة 100% من الإيرادات**. الشرط الوحيد هو إضافة النسبة التالية في قسم الكريدت/الشكر في اللعبة:

> **"محرك اللعبة/الفيزياء: NextLevel Loco (https://x.com/legend_3225)"**

يرجى الاطلاع على ملف [`LICENSE.txt`](LICENSE.txt) للحصول على تفاصيل الترخيص الكاملة.

## الميزات الرئيسية

- 🚀 **محاكاة الموائع SPH عالية الأداء** — فيزياء موائع واقعية، ثلاث مراحل (سائل/بخار/جليد)، أكثر من 65,000 جسيم
- 🌡️ **نظام ديناميكا حرارية متقدم ودورة طبيعية** — نقل الحرارة، التبخر، التكثيف، التجمد، الذوبان؛ تحولات الطور في الوقت الفعلي
- 🖥️ **معايير C++20 الحديثة وخط أنابيب Direct3D 11** — رياضيات مسرعة SSE 4.1، نظام ECS صديق للذاكرة المؤقتة، تجمع خيوط قائم على المهام، صوت XAudio2، مقبض ألعاب XInput
- 🛡️ **حماية آمنة لمكافحة العبث وصديقة للأجهزة** — تحقق تشفيري متسلسل بالتجزئة، آلية تدمير ذاتي آمنة من 5 مراحل
- 📦 **SDK ذو رأس واحد وتثبيت CMake** — جميع الوحدات عبر `#include "engine/engine.hpp"`، توزيع احترافي لمجموعة SDK

## كيفية الاستخدام

1. **تثبيت SDK:** قم ببناء المحرك، ثم:
   ```
   cmake --install build --prefix install
   ```
   ينتج عن ذلك `include/engine/` و `lib/engine.lib` و `cmake/EngineConfig.cmake`.

2. **التضمين في مشروعك:** أضف إلى ملف CMakeLists.txt الخاص بك:
   ```cmake
   find_package(Engine REQUIRED)
   target_link_libraries(mygame PRIVATE Engine::engine)
   target_include_directories(mygame PRIVATE ${CMAKE_SOURCE_DIR})
   ```

3. **في الكود الخاص بك:**
   ```cpp
   #include "engine/engine.hpp"

   int main() {
       Engine engine;
       if (!engine.init(1280, 720, "My Game")) return 1;
       engine.set_frame_callback([](Renderer& r, ECS& e, Input& i, f32 dt) {
           // منطق لعبتك هنا
       });
       engine.run();
       return 0;
   }
   ```

4. **بناء:**
   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cd مشروعك
   cmake --build build --config Release
   ```

---

## Build

```bat
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
cd C:\path\to\project
cmake --build build --config Release
```

## License

This project is licensed under the **NextLevel Loco Custom Attribution License**.  
See [`LICENSE.txt`](LICENSE.txt) for details.

---

Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.  
Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
