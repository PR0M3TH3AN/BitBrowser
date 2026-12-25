#!/bin/sh
# Can the public version, signed with its own key, be installed over a test build without removing it?
# A tiny app and keys made for this run; no real key is touched. Android calls it key rotation.
#   sh tests/key-handover/test.sh [serial of a running emulator]
# Without an emulator it stops after the checks on the files. ANDROID_HOME needs build-tools and a platform.
set -eu
T=$(ls -d "$ANDROID_HOME"/build-tools/* | sort -V | tail -1)
P=$(ls -d "$ANDROID_HOME"/platforms/android-* | sort -V | tail -1)/android.jar
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
APP=network.bitblocks.keyhandover
PW=$(od -An -N18 -tx1 /dev/urandom | tr -d ' \n'); export PW
mkdir -p "$D/src" "$D/o"
cat > "$D/src/A.java" <<J
package $APP;
public class A extends android.app.Activity {
    @Override protected void onCreate(android.os.Bundle b) {
        super.onCreate(b);
        android.content.SharedPreferences p = getSharedPreferences("p", 0);
        if (!p.contains("mark")) p.edit().putString("mark", getIntent().getStringExtra("mark")).commit();
        android.util.Log.i("KeyHandover", "mark=" + p.getString("mark", ""));
        try {
            android.content.pm.SigningInfo s = getPackageManager().getPackageInfo(getPackageName(),
                    android.content.pm.PackageManager.GET_SIGNING_CERTIFICATES).signingInfo;
            android.util.Log.i("KeyHandover", "key=" + names(s.getApkContentsSigners()) + "; before and now="
                    + names(s.getSigningCertificateHistory()));
        } catch (Exception e) { android.util.Log.i("KeyHandover", "key unknown: " + e); }
    }
    private static String names(android.content.pm.Signature[] all) throws Exception {
        StringBuilder out = new StringBuilder();
        for (android.content.pm.Signature one : all) out.append(out.length() == 0 ? "" : " > ").append(
                ((java.security.cert.X509Certificate) java.security.cert.CertificateFactory.getInstance("X.509")
                .generateCertificate(new java.io.ByteArrayInputStream(one.toByteArray()))).getSubjectDN().getName());
        return out.toString();
    }
}
J
javac -nowarn -source 8 -target 8 -cp "$P" -d "$D/o" "$D/src/A.java" 2>/dev/null
"$T/d8" --min-api 28 --lib "$P" --output "$D" "$D"/o/network/bitblocks/keyhandover/*.class
for k in old new; do
    keytool -genkeypair -keystore "$D/$k.p12" -storetype PKCS12 -alias k -keyalg RSA -keysize 2048 \
        -validity 30 -storepass "$PW" -dname "CN=throwaway $k" 2>/dev/null
done
make() { # version file, unsigned
    cat > "$D/AndroidManifest.xml" <<X
<manifest xmlns:android="http://schemas.android.com/apk/res/android" package="$APP" android:versionCode="$1">
<uses-sdk android:minSdkVersion="28" android:targetSdkVersion="32"/>
<application android:label="Key handover" android:hasCode="true"><activity android:name=".A" android:exported="true"/></application>
</manifest>
X
    "$T/aapt2" link -I "$P" --manifest "$D/AndroidManifest.xml" -o "$D/u.apk"
    (cd "$D" && zip -q u.apk classes.dex)
    "$T/zipalign" -f 4 "$D/u.apk" "$D/$2.raw"
}
sign() { in=$1; out=$2; shift 2; "$T/apksigner" sign "$@" --ks-pass env:PW --out "$D/$out.apk" "$D/$in.raw"; }
says() { "$T/apksigner" verify --print-certs "$D/$1.apk" | grep -q "certificate DN: CN=throwaway $2" || { echo "$1 isn't signed with the $2 key"; exit 1; }; }

for v in 1 2 3 4; do make $v v$v; done
# The one step that needs both keys. The old one may only hand over what the app has stored.
"$T/apksigner" rotate --out "$D/lineage" --old-signer --ks "$D/old.p12" --ks-pass env:PW \
    --set-installed-data true --set-shared-uid false --set-permission false --set-rollback false --set-auth false \
    --new-signer --ks "$D/new.p12" --ks-pass env:PW
sign v1 test --ks "$D/old.p12"
sign v2 stranger --ks "$D/new.p12"
# The new key counts from Android 9 (API 28) on; left alone, the tool would use it only from Android 13.
sign v2 public --ks "$D/new.p12" --lineage "$D/lineage" --rotation-min-sdk-version 28 \
    --v1-signing-enabled false --v2-signing-enabled false  # those formats would need the old key too
sign v3 oldagain --ks "$D/old.p12"
sign v4 later --ks "$D/new.p12"
says test old; says public new; says later new
"$T/apksigner" verify --min-sdk-version 28 --max-sdk-version 30 --print-certs "$D/public.apk" | grep "certificate DN"
echo "Files: the public one needs only the new key and the lineage."
[ $# -gt 0 ] || { echo "No emulator given: nothing was installed."; exit 0; }

adb() { "$ANDROID_HOME/platform-tools/adb" -s "$SERIAL" "$@"; }
SERIAL=$1
case $SERIAL in emulator-*) ;; *) echo "Only on an emulator."; exit 1;; esac
adb uninstall $APP >/dev/null 2>&1 || true
yes_() { adb install -r "$D/$1.apk" 2>&1 | grep -q Success || { echo "FAILED: $1 didn't install"; exit 1; }; echo "ok   $1 installs over it"; }
no_() { if adb install -r "$D/$1.apk" 2>&1 | grep -q Success; then echo "FAILED: $1 installed"; exit 1; fi; echo "ok   $1 is refused"; }
# mark <what to store if nothing is> <the key Android must name>
mark() {
    adb logcat -c; adb shell am start -S -W -n $APP/.A --es mark "$1" >/dev/null; sleep 3
    adb logcat -d -s KeyHandover:I | tr -d '\r' > "$D/log"
    sed -n 's/.*KeyHandover: /     Android says: /p' "$D/log"
    grep -q "mark=kept" "$D/log" || { echo "FAILED: what the app had stored is gone"; exit 1; }
    grep -q "key=CN=throwaway $2;" "$D/log" || { echo "FAILED: Android doesn't see the $2 key"; exit 1; }
    echo "ok   what it had stored is there, and the key is the $2 one"
}
echo "Android $(adb shell getprop ro.build.version.release | tr -d '\r'), API $(adb shell getprop ro.build.version.sdk | tr -d '\r')"
yes_ test; mark kept old
no_ stranger            # the new key alone, as it would be without the handover
yes_ public; mark lost new  # the handover
no_ oldagain            # whoever has the old key can't go back over it
yes_ later; mark lost new   # later versions don't need the lineage
adb uninstall $APP >/dev/null
echo "Key handover: all as hoped."
