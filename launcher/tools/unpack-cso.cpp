#include "cso.hpp"
int main(int argc, char **argv) {
  QCoreApplication app(argc, argv);
  if (argc != 3)
    return 2;
  QFile source(app.arguments()[1]), output(app.arguments()[2]);
  if (!source.open(QIODevice::ReadOnly))
    return 3;
  if (!output.open(QIODevice::WriteOnly | QIODevice::NewOnly))
    return 1;
  if (cso::expand(source, output))
    return 0;
  const bool io = output.error() != QFileDevice::NoError;
  output.remove();
  return io ? 1 : 3;
}
