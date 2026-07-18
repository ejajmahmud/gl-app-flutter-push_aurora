/**
 * SPDX-FileCopyrightText: 2025 Open Mobile Platform LLC <community@omp.ru>
 * SPDX-License-Identifier: BSD-3-Clause
*/

#include <flutter/flutter_compatibility_qt.h>
#include "generated_plugin_registrant.h"

int main(int argc, char* argv[]) {
    aurora::FlutterApp app(argc, argv);
    aurora::EnableQtCompatibility();
    return app.exec();
}
