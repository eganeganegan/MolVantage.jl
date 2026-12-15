#pragma once

#include <QString>

namespace molvantage {

struct ApplicationPaths {
    QString project;
    QString coreLibrary;
    QString juliaBin;
    bool bundled;
};

[[nodiscard]] ApplicationPaths applicationPaths();

} // namespace molvantage
