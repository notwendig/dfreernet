# Geltungsbereich der Lizenz

[English](SCOPE.md) | [Deutsch](SCOPE.de.md)

Copyright (c) 2026 Jürgen Willi Sievers für den eigenständig erstellten Code
dieses Projekts.

Der Rechteinhaber stellt den eigenständig erstellten Programmcode, die
Build-Skripte und Tests in `src/`, `scripts/`, `tests/`, `CMakeLists.txt`, `cmake/`,
`qt_iredit/`, `qt_attendant/`, `qt_bgm_remote/` und `android_bgm_remote/` unter die **GNU GPL Version 3 ausschließlich** (`GPL-3.0-only`);
maßgeblich ist der Wortlaut in [`LICENSE`](LICENSE). Diese Freigabe gilt nur
für Inhalte, für die der Rechteinhaber die entsprechenden Rechte besitzt.

Die Freigabe **umfasst keine** von Dritten abgeleiteten Katalog- und
Referenzdaten. Insbesondere sind `resources/dfreernet.sqlite3`, die darin
enthaltenen Parameter-, Menü-, Text-, Vorlagen- und Referenzdaten,
`src/qt/translation_keys.hpp`, der Übersetzungskatalog in `translations/`,
Originalsoftware, Original-RND-Dateien, ausgelesene Controllerkonfigurationen
und sonstige Inhalte Dritter ausgenommen. Dokumentation und projektspezifische
Daten werden durch diese Codelizenz nicht erfasst, sofern nichts anderes
angegeben ist. Siehe [Datenherkunft](resources/PROVENANCE.de.md).

Das Repository enthält den ausgenommenen Katalog, damit sich der aktuelle
Stand bauen lässt. Die GPL-Freigabe für eigenen Code erlaubt keine Weitergabe
der ausgenommenen Daten oder einer Binärdatei, die diese einbettet. Die
öffentliche Lesbarkeit des Repositories ist keine Lizenz zur Nutzung fremder
Inhalte. Vor der Weitergabe einer vollständigen Anwendung oder abgeleiteter
Daten sind die nötigen Rechte zu klären.

Die erzeugten Gradle-Wrapper-Skripte und die JAR in `android_bgm_remote/` behalten ihre Apache-2.0-Upstream-Lizenz; siehe `android_bgm_remote/gradle/wrapper/LICENSE` und `NOTICE`.
