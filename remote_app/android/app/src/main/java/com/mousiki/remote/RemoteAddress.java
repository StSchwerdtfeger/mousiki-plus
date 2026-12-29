package com.mousiki.remote;

import java.util.Locale;

/** The address of a remote, made of what the connect screen holds. Plain Java, so it can be tried without a phone. */
final class RemoteAddress {

    private RemoteAddress() {
    }

    /**
     * "192.168.1.20" + "4747" -> "http://192.168.1.20:4747"; "https://192.168.1.20" (a reverse proxy in front of Mousiki) stays
     * https. The usual port of the scheme is left out, as the web view leaves it out of the addresses it reports.
     */
    static String base(String host, String port) {
        String h = host.trim().toLowerCase(Locale.ROOT);
        String scheme = "http";
        if (h.startsWith("https://")) {
            scheme = "https";
            h = h.substring("https://".length());
        } else if (h.startsWith("http://")) {
            h = h.substring("http://".length());
        }
        String p = port.trim();
        boolean usual = p.equals(scheme.equals("https") ? "443" : "80");
        return scheme + "://" + h + (usual || p.isEmpty() ? "" : ":" + p);
    }

    /** Whether `url` belongs to the remote at `base` (and not to a host whose name only starts the same way). */
    static boolean isUnder(String url, String base) {
        return !base.isEmpty() && (url.equals(base) || url.startsWith(base + "/"));
    }

    /** `base` as it is shown to the user: without the "http://" that nobody typed. */
    static String shown(String base) {
        return base.startsWith("http://") ? base.substring("http://".length()) : base;
    }
}
