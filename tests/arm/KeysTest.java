// SPDX-License-Identifier: MIT
// The keys on an arm (wolvic 0273), from every language's own key file. Arguments: res/xml, and a file for the places.
import com.igalia.wolvic.input.ArmKeys;
import java.io.*;
import java.util.*;
import org.w3c.dom.*;

public class KeysTest {
    static final String APP = "http://schemas.android.com/apk/res-auto";
    static int bad;
    static void check(boolean ok, String what) { if (!ok) { bad++; System.out.println("FAILED: " + what); } }
    static final Map<ArmKeys.Key, String> names = new IdentityHashMap<>();

    static List<List<ArmKeys.Key>> read(File file) throws Exception {
        var factory = javax.xml.parsers.DocumentBuilderFactory.newInstance();
        factory.setNamespaceAware(true);
        NodeList rows = factory.newDocumentBuilder().parse(file).getElementsByTagName("Row");
        List<List<ArmKeys.Key>> out = ArmKeys.rows(rows.getLength());
        for (int r = 0; r < rows.getLength(); r++) {
            NodeList keys = ((Element) rows.item(r)).getElementsByTagName("Key");
            for (int k = 0; k < keys.getLength(); k++) {
                Element key = (Element) keys.item(k);
                String code = key.getAttributeNS(APP, "codes"), label = key.getAttributeNS(APP, "keyLabel");
                if (label.length() == 2 && label.charAt(0) == '\\') label = label.substring(1);
                ArmKeys.Key made = new ArmKeys.Key(code.isEmpty() ? label.charAt(0) : Integer.decode(code.split(",")[0]),
                        !key.getAttributeNS(APP, "keyHeight").isEmpty(),
                        k == 0 && key.getAttributeNS(APP, "horizontalGap").contains("left_margin") ? 20 : 0, key);
                names.put(made, label);
                out.get(r).add(made);
            }
        }
        return out;
    }

    static int count(List<List<ArmKeys.Key>> rows, int code) {
        int n = 0;
        for (var row : rows) for (var key : row) if (key.code == code) n++;
        return n;
    }

    public static void main(String[] args) throws Exception {
        final double CM = 35.9 / ArmKeys.WIDTH; // a dp on the arm
        File[] files = new File(args[0]).listFiles((d, n) -> n.startsWith("keyboard_") && !n.contains("popup") && !n.contains("numeric"));
        Arrays.sort(files);
        int letters = 0;
        try (PrintWriter places = new PrintWriter(args[1], "UTF-8")) {
            for (File file : files) {
                String name = file.getName().replace("keyboard_", "").replace(".xml", "");
                boolean arm = name.startsWith("arm_"), signs = name.startsWith("symbols");
                boolean line = name.matches(".*(pinyin|zhuyin|japanese)");
                // Off the arm only these scripts' own signs are used on it.
                if (signs && !line) continue;
                var rows = read(file);
                Set<Integer> had = new HashSet<>();
                for (var row : rows) for (var key : row) had.add(key.code);
                boolean isLetters = !arm && !signs;
                if (isLetters) letters++;
                ArmKeys.edit(rows, isLetters);
                int high = ArmKeys.height(rows.size(), line);
                float width = ArmKeys.WIDTH - 2 * ArmKeys.PAD, height = high - 2 * ArmKeys.PAD - (line ? 36 : 0);
                ArmKeys.place(rows, width, height);

                List<ArmKeys.Key> all = new ArrayList<>();
                rows.forEach(all::addAll);
                float narrow = 1e9f, low = 1e9f;
                for (var a : all) {
                    narrow = Math.min(narrow, a.width);
                    low = Math.min(low, a.height);
                    check(a.x >= -.01 && a.y >= -.01 && a.x + a.width <= width + .01 && a.y + a.height <= height + .01,
                            name + ": " + (char) a.code + " is within the window");
                    for (var b : all) if (a != b)
                        check(a.x + a.width + ArmKeys.GAP <= b.x + .01 || b.x + b.width + ArmKeys.GAP <= a.x + .01
                                || a.y + a.height + ArmKeys.GAP <= b.y + .01 || b.y + b.height + ArmKeys.GAP <= a.y + .01,
                                name + ": no two keys touch: " + a.code + " " + b.code);
                    places.printf(Locale.ROOT, "%s\t%d\t%d\t%s\t%.2f\t%.2f\t%.2f\t%.2f%n", name, high, a.code,
                            a.changed || a.from == null ? "" : names.get(a), a.x, a.y, a.width, a.height);
                }
                for (var row : rows) {
                    var end = row.get(row.size() - 1);
                    boolean under = rows.indexOf(row) > 0 && rows.get(rows.indexOf(row) - 1).stream().anyMatch(k -> k.tall);
                    check(under || Math.abs(end.x + end.width - width) < .1, name + ": each row is as wide as the window");
                }
                double w45 = angle(narrow * CM, 45), h45 = angle(low * CM, 45), w55 = angle(narrow * CM, 55), h55 = angle(low * CM, 55);
                System.out.printf(Locale.ROOT, "%-18s %d rows, key %.2f x %.2f cm, at 45 cm %.2f x %.2f, at 55 cm %.2f x %.2f degrees%n",
                        name, rows.size(), narrow * CM, low * CM, w45, h45, w55, h55);
                check(w45 >= 2.5 && h45 >= 2.5, name + ": 2.5 degrees at least at 45 cm");
                if (high == ArmKeys.HEIGHT) check(w55 >= 2.5 && h55 >= 2.5, name + ": and at 55 cm");

                check(count(rows, ArmKeys.HIDE) == 1 && count(rows, ArmKeys.MICROPHONE) == 1 && count(rows, ArmKeys.DELETE) == 1
                        && count(rows, ArmKeys.ENTER) == 1 && count(rows, ArmKeys.SPACE) == 1 && count(rows, ArmKeys.MODE) == 1
                        && count(rows, -12) == 1, name + ": the keys nobody can do without, once each");
                check(count(rows, ArmKeys.DOMAIN) == 0, name + ": no .com");
                var last = rows.get(rows.size() - 1);
                int hide = -1;
                for (int i = 0; i < last.size(); i++) if (last.get(i).code == ArmKeys.HIDE) hide = i;
                check(hide == last.size() - 2 && last.get(hide + 1).code == ArmKeys.MICROPHONE && last.get(hide - 1).code != '?',
                        name + ": away from the signs people use, the key that puts the keys away stands beside the microphone");
                if (isLetters && count(rows, 'q') > 0) {
                    check(count(rows, '\'') == 1, name + ": an apostrophe among the letters");
                    check(rows.get(0).stream().noneMatch(k -> k.code == '_'), name + ": no _ in the first row");
                }
                // What a language has as letters stays. The signs are on the other pages.
                for (var a : had) if (Character.isLetter(a) && isLetters) check(count(rows, a) >= 1, name + ": keeps " + (char) (int) a);
            }
        }
        check(letters == 19, "all languages, and Thai's second page: " + letters);
        // Every sign that is on today's keyboard is still on one of the pages.
        Set<Integer> there = new HashSet<>(), today = new HashSet<>();
        for (String f : new String[]{"arm_numbers", "arm_signs", "qwerty"}) {
            var rows = read(new File(args[0], "keyboard_" + f + ".xml"));
            ArmKeys.edit(rows, f.equals("qwerty"));
            for (var row : rows) for (var key : row) there.add(key.code);
        }
        for (String f : new String[]{"symbols", "numeric", "qwerty"})
            for (var row : read(new File(args[0], "keyboard_" + f + ".xml"))) for (var key : row) if (key.code > 32) today.add(key.code);
        today.removeAll(there);
        StringBuilder gone = new StringBuilder();
        for (int c : today) gone.appendCodePoint(c);
        check(gone.length() == 0, "no sign is lost: " + gone);
        check(ArmKeys.pageHeight(ArmKeys.HEIGHT) >= 267 && ArmKeys.pageHeight(ArmKeys.HEIGHT_FIVE) >= 220,
                "the page keeps the height its app was promised: " + ArmKeys.pageHeight(ArmKeys.HEIGHT) + ", " + ArmKeys.pageHeight(ArmKeys.HEIGHT_FIVE));
        System.out.println("page " + ArmKeys.pageHeight(ArmKeys.HEIGHT) + " and " + ArmKeys.pageHeight(ArmKeys.HEIGHT_FIVE));
        if (bad > 0) System.exit(1);
        System.out.println("Keys tests passed");
    }
    static double angle(double cm, double far) { return Math.toDegrees(2 * Math.atan(cm / 2 / far)); }
}
