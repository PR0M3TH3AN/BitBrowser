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
    private static final String T = "KeyHandover", KEY = "sealed";
    @Override protected void onCreate(android.os.Bundle b) {
        super.onCreate(b);
        // The first start stores four things; every later one only reads them.
        String mark = getIntent().getStringExtra("mark");
        boolean first = "kept".equals(mark);
        android.util.Log.i(T, "setting=" + tried(() -> setting(first ? mark : null)));
        android.util.Log.i(T, "file=" + tried(() -> file(first ? mark : null)));
        android.util.Log.i(T, "database=" + tried(() -> database(first ? mark : null)));
        android.util.Log.i(T, "keystore=" + tried(() -> sealed(first ? mark : null)));
        try {
            android.content.pm.SigningInfo s = getPackageManager().getPackageInfo(getPackageName(),
                    android.content.pm.PackageManager.GET_SIGNING_CERTIFICATES).signingInfo;
            android.util.Log.i("KeyHandover", "key=" + names(s.getApkContentsSigners()) + "; before and now="
                    + names(s.getSigningCertificateHistory()));
        } catch (Exception e) { android.util.Log.i("KeyHandover", "key unknown: " + e); }
    }
    interface Try { String run() throws Exception; }
    private static String tried(Try what) {
        try { return what.run(); } catch (Exception e) { return "LOST (" + e + ")"; }
    }
    private String setting(String put) {
        android.content.SharedPreferences p = getSharedPreferences("p", 0);
        if (put != null) p.edit().putString("mark", put).commit();
        return p.getString("mark", "LOST");
    }
    private String file(String put) throws Exception { return new String(bytes("f", put == null ? null : put.getBytes())); }
    private byte[] bytes(String name, byte[] put) throws Exception {
        java.io.File f = new java.io.File(getFilesDir(), name);
        if (put != null) java.nio.file.Files.write(f.toPath(), put);
        return java.nio.file.Files.readAllBytes(f.toPath());
    }
    private String database(String put) {
        android.database.sqlite.SQLiteDatabase d = openOrCreateDatabase("d", 0, null);
        try {
            d.execSQL("CREATE TABLE IF NOT EXISTS t (v TEXT)");
            if (put != null) d.execSQL("INSERT INTO t VALUES (?)", new Object[]{put});
            android.database.Cursor c = d.rawQuery("SELECT v FROM t", null);
            try { return c.moveToFirst() ? c.getString(0) : "LOST"; } finally { c.close(); }
        } finally { d.close(); }
    }
    /** Sealed with a key that never leaves the headset's own key store. */
    private String sealed(String put) throws Exception {
        java.security.KeyStore store = java.security.KeyStore.getInstance("AndroidKeyStore");
        store.load(null);
        javax.crypto.Cipher c = javax.crypto.Cipher.getInstance("AES/GCM/NoPadding");
        if (put != null) {
            javax.crypto.KeyGenerator g = javax.crypto.KeyGenerator.getInstance("AES", "AndroidKeyStore");
            g.init(new android.security.keystore.KeyGenParameterSpec.Builder(KEY, 3) // encrypt and decrypt
                    .setBlockModes("GCM").setEncryptionPaddings("NoPadding").build());
            c.init(javax.crypto.Cipher.ENCRYPT_MODE, g.generateKey());
            bytes("iv", c.getIV());
            bytes("s", c.doFinal(put.getBytes()));
        }
        java.security.Key key = store.getKey(KEY, null);
        if (key == null) return "LOST (no key)";
        c = javax.crypto.Cipher.getInstance("AES/GCM/NoPadding");
        c.init(javax.crypto.Cipher.DECRYPT_MODE, key, new javax.crypto.spec.GCMParameterSpec(128, bytes("iv", null)));
        return new String(c.doFinal(bytes("s", null)));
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
javac -nowarn -source 8 -target 8 -cp "$P" -d "$D/o" "$D/src/A.java" 2>"$D/javac" || { cat "$D/javac"; exit 1; }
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
# The new key counts from Android 9 (API 28) on. Left alone, the tool uses it only from Android 13, in a second block,
# and Android 11 would still see the old one: green without ever having changed the key.
sign v2 public --ks "$D/new.p12" --lineage "$D/lineage" --rotation-min-sdk-version 28 \
    --v1-signing-enabled false --v2-signing-enabled false  # those formats would need the old key too
sign v3 oldagain --ks "$D/old.p12"
sign v4 later --ks "$D/new.p12"
says test old; says public new; says later new
for api in 28 30 32 33 34 36; do
    who=$("$T/apksigner" verify --min-sdk-version $api --max-sdk-version $api --print-certs "$D/public.apk" | sed -n 's/.*certificate DN: //p')
    echo "     In the public file, API $api sees: $who"
    [ "$who" = "CN=throwaway new" ] || exit 1
done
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
    for what in setting file database keystore; do
        grep -q "$what=kept" "$D/log" || { echo "FAILED: $what: what the app had stored is gone"; exit 1; }
    done
    grep -q "key=CN=throwaway $2;" "$D/log" || { echo "FAILED: Android doesn't see the $2 key"; exit 1; }
    echo "ok   setting, file, database and key store are readable, and the key is the $2 one"
}
echo "Android $(adb shell getprop ro.build.version.release | tr -d '\r'), API $(adb shell getprop ro.build.version.sdk | tr -d '\r')"
yes_ test; mark kept old
no_ stranger            # the new key alone, as it would be without the handover
yes_ public; mark lost new  # the handover
no_ oldagain            # whoever has the old key can't go back over it
yes_ later; mark lost new   # later versions don't need the lineage
adb uninstall $APP >/dev/null
echo "Key handover: all as hoped."
