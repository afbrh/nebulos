#!/bin/bash
# Builds snes_assets (a JVM program) from the app's own Kotlin asset builders. Uses the Kotlin compiler Gradle ships with.
set -e
here=$(cd "$(dirname "$0")" && pwd)
nebulos=$here/../../..
out=${1:-$here/../../../../nebulos-mac-builder-work/tools/snes_assets}
JAVA_HOME=${JAVA_HOME:-$HOME/android-dev/jdk-17.0.20.1+1/Contents/Home}
lib=$(ls -d "$HOME"/.gradle/wrapper/dists/gradle-8.*-bin/*/gradle-8.*/lib | tail -1)
mkdir -p "$out"
cp="$lib/kotlin-compiler-embeddable-2.0.21.jar:$lib/kotlin-stdlib-2.0.21.jar:$lib/kotlin-script-runtime-2.0.21.jar:$lib/kotlin-reflect-2.0.21.jar:$lib/kotlin-daemon-embeddable-2.0.21.jar:$lib/trove4j-1.0.20200330.jar:$lib/kotlinx-coroutines-core-jvm-1.6.4.jar:$lib/annotations-24.0.1.jar"
"$JAVA_HOME/bin/java" -cp "$cp" org.jetbrains.kotlin.cli.jvm.K2JVMCompiler -no-stdlib -no-reflect -cp "$lib/kotlin-stdlib-2.0.21.jar" -d "$out/classes" \
  "$here/Main.kt" "$nebulos/core-zelda3/src/main/java/com/noryan/nebulos/core/zelda3/Zelda3Assets.kt" "$nebulos/core-smw/src/main/java/com/noryan/nebulos/core/smw/SmwAssets.kt"
cp "$lib/kotlin-stdlib-2.0.21.jar" "$out/"
cat > "$out/snes_assets" <<EOS
#!/bin/bash
d=\$(cd "\$(dirname "\$0")" && pwd)
exec "$JAVA_HOME/bin/java" -cp "\$d/classes:\$d/kotlin-stdlib-2.0.21.jar" MainKt "\$@"
EOS
chmod +x "$out/snes_assets"
echo "built $out/snes_assets"
