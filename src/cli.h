#pragma once

#include <QStringList>

// Handles non-GUI CLI subcommands (`tally add`, `tally summary`, `tally list`,
// `tally export`, `tally skill install`) so terminal workflows and agents can
// drive Tally without a display. Returns an exit code (0/1).
int runCliCommand(const QStringList &args, const QString &dataFilePath = {},
                  const QString &skillTargetPath = {});
bool isGuiInvocation(const QStringList &args);
