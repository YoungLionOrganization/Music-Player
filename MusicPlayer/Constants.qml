// YoungLion Music Player — Dark Gold design tokens / Qt Quick 6.5+
// Standalone QML singleton. No Controls style or C++ backend required.
// Palette -> semantic tokens -> component aliases. All colors are sRGB.
pragma Singleton
import QtQuick
import QtCore

QtObject {
    id: root

    // ---- Application identity ----
    // Keep appId in sync with CMake, desktop entry and package manifests.
    // Set the actual release version with QCoreApplication::setApplicationVersion().
    readonly property string appName: "YoungLion Music Player"
    readonly property string appShortName: "Music Player"
    readonly property string appId: "xyz.younglion.musicplayer"
    readonly property string appVersion: Qt.application.version
    readonly property string organizationName: "YoungLion"
    readonly property string organizationDomain: "younglion.xyz"
    readonly property string publisherName: organizationName
    readonly property url websiteUrl: "https://younglion.xyz/"
    readonly property string appDescription: qsTr("A cross-platform music player by YoungLion.")
    readonly property string appCategory: "AudioVideo;Audio;Player;"
    readonly property string brandName: "YoungLion"
    readonly property string themeName: "YoungLion Dark Gold"
    readonly property string lightThemeName: "YoungLion Light Gold"
    readonly property string darkThemeName: "YoungLion Dark Gold"
    readonly property string activeThemeName: hasCustomAccent ? (isDark ? "YoungLion Dark Custom" : "YoungLion Light Custom") : (isDark ? darkThemeName : lightThemeName)
    readonly property string defaultTheme: "dark"
    readonly property string defaultLocale: "system"
    readonly property string applicationTitle: appName
    property alias applicationName: root.appName
    property alias applicationVersion: root.appVersion
    property alias applicationId: root.appId
    property alias applicationDescription: root.appDescription
    property alias developerName: root.organizationName
    property alias appPublisher: root.publisherName
    property alias appWebsite: root.websiteUrl
    property alias brand: root.brandName

    // ---- Theme configuration ----
    property string customAccent: ""
    property Settings themeColorSettings: Settings {
        category: "ThemeColors"
        property alias accent: root.customAccent
    }
    readonly property bool hasCustomAccent: /^#[0-9a-fA-F]{6}$/.test(customAccent)
    readonly property color chosenAccent: hasCustomAccent ? customAccent : "#D4AF37"
    function luminance(c) {
        function linear(v) { return v <= 0.04045 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4) }
        return 0.2126 * linear(c.r) + 0.7152 * linear(c.g) + 0.0722 * linear(c.b)
    }
    function contrast(a, b) {
        const x = luminance(a), y = luminance(b)
        return (Math.max(x, y) + 0.05) / (Math.min(x, y) + 0.05)
    }
    function readableAccent(c, surfaceColor) {
        const target = luminance(surfaceColor) < 0.18 ? white : black
        for (let i = 0; i <= 20; ++i) {
            const candidate = mix(c, target, i / 20)
            if (contrast(candidate, surfaceColor) >= 4.5)
                return candidate
        }
        return target
    }
    function themedColor(fallback, amount) {
        return hasCustomAccent ? mix(accent, isDark ? white : black, amount || 0) : fallback
    }
    function themedSurface(fallback, amount) {
        return hasCustomAccent ? mix(surface, chosenAccent, amount) : fallback
    }
    // Start from achromatic bases rather than mixing a new accent into Gold.
    // This keeps all surfaces, text and outlines in the selected hue family.
    function paletteTone(lightFallback: color, darkFallback: color, lightBase: color, darkBase: color, lightTint: real, darkTint: real): color {
        return hasCustomAccent
            ? mix(tone(lightBase, darkBase), chosenAccent, tone(lightTint, darkTint))
            : tone(lightFallback, darkFallback)
    }
    function spectrumShade(fallback, amount) {
        return hasCustomAccent ? mix(accent, surface, amount) : fallback
    }
    // A coordinated three-stop visualizer palette. Rotate the selected hue
    // in opposite directions for richer gradients, without leaking Gold into
    // a custom theme. Achromatic custom colors remain achromatic.
    function visualHue(shift: real, lightness: real, saturationScale: real): color {
        const hue = chosenAccent.hslHue
        const saturation = Math.min(1, chosenAccent.hslSaturation * saturationScale)
        return Qt.hsla(hue < 0 ? 0 : (hue + shift + 1) % 1,
                       saturation, lightness, 1)
    }
    readonly property color spectrumBase: hasCustomAccent
        ? visualHue(-0.045, isDark ? 0.40 : 0.27, 0.90)
        : tone(gold700, gold600)
    readonly property color spectrumMiddle: hasCustomAccent
        ? visualHue(0, isDark ? 0.56 : 0.39, 1.05)
        : tone(gold600, lionGold)
    readonly property color spectrumTip: hasCustomAccent
        ? visualHue(0.075, isDark ? 0.76 : 0.47, 0.90)
        : tone(gold500, lionGoldBright)
    function visualizerGradient(level: real): color {
        const t = Math.max(0, Math.min(1, level))
        return t <= 0.55 ? mix(spectrumBase, spectrumMiddle, t / 0.55)
                         : mix(spectrumMiddle, spectrumTip, (t - 0.55) / 0.45)
    }
    readonly property color orbitQuiet: mix(surface, spectrumBase, 0.45)
    readonly property color orbitLow: spectrumBase
    // Canvas surfaces are imperative. A single revision signal invalidates
    // every gradient and cached drawing even while playback is paused.
    readonly property string paletteRevision: effectiveTheme + ":" + customAccent

    property string themeMode: defaultTheme
    readonly property bool systemDark: Qt.styleHints.colorScheme === Qt.ColorScheme.Dark
    readonly property bool isDark: themeMode === "dark" || (themeMode !== "light" && systemDark)
    readonly property bool isLight: !isDark
    readonly property string effectiveTheme: isDark ? "dark" : "light"
    property bool highContrast: false
    property bool reduceMotion: false
    // Visual smoothing is independent from playback/PCM analysis.
    property bool visualSmoothing: true
    property int visualAttackMs: 65
    property int visualReleaseMs: 280
    property int visualTransitionMs: 320
    property Settings visualizationSettings: Settings {
        category: "VisualizationMotion"
        property alias smoothing: root.visualSmoothing
        property alias attackMs: root.visualAttackMs
        property alias releaseMs: root.visualReleaseMs
        property alias transitionMs: root.visualTransitionMs
    }
    readonly property bool smoothVisuals: visualSmoothing && !reduceMotion
    readonly property int visualFadeDuration: smoothVisuals ? Math.max(0, Math.min(1200, visualTransitionMs)) : 0
    readonly property bool mobileVisualBudget: Qt.platform.os === "android" || Qt.platform.os === "ios"
    readonly property int visualFrameInterval: reduceMotion ? 50 : mobileVisualBudget ? 33 : 16
    readonly property int scopeFrameInterval: reduceMotion || mobileVisualBudget ? 50 : 33
    readonly property int visualHoldMs: smoothVisuals ? Math.min(350, Math.max(50, Math.round(visualReleaseMs * 0.7))) : 0
    function visualStep(current: real, target: real, dt: real): real {
        if (!smoothVisuals)
            return target
        const tau = Math.max(0.001, Math.min(2, (target > current ? visualAttackMs : visualReleaseMs) / 1000))
        const value = current + (target - current) * (1 - Math.exp(-Math.max(0, dt) / tau))
        return Math.abs(target - value) < 0.001 ? target : value
    }
    function visualBlend(dt: real): real {
        return smoothVisuals ? 1 - Math.exp(-Math.max(0, dt) / Math.max(0.001, Math.min(2, visualAttackMs / 1000))) : 1
    }
    function resetVisualMotion() {
        visualSmoothing = true
        visualAttackMs = 65
        visualReleaseMs = 280
        visualTransitionMs = 320
    }
    property real uiScale: 1.0
    property real textScale: 1.0
    property real viewportWidth: 1024
    property real viewportHeight: 768
    property bool preferTouch: Qt.platform.os === "android" || Qt.platform.os === "ios"
    property real safeAreaTop: 0
    property real safeAreaBottom: 0
    property real safeAreaLeft: 0
    property real safeAreaRight: 0
    property bool artworkAccentEnabled: false
    property color artworkAccentColor: gold400
    function setTheme(mode) { if (mode === "system" || mode === "light" || mode === "dark") root.themeMode = mode }
    function toggleTheme() { setTheme(isDark ? "light" : "dark") }
    function dp(value) { return Math.round(value * Math.max(0.75, Math.min(2.0, root.uiScale))) }
    function sp(value) { return Math.round(value * Math.max(0.75, Math.min(2.0, root.uiScale)) * Math.max(0.8, Math.min(2.0, root.textScale))) }
    function tone(lightColor, darkColor) { return root.isDark ? darkColor : lightColor }
    function withAlpha(c, opacity) { return Qt.rgba(c.r, c.g, c.b, Math.max(0, Math.min(1, opacity))) }
    function mix(a, b, amount) { var t = Math.max(0, Math.min(1, amount)); return Qt.rgba(a.r + (b.r-a.r)*t, a.g + (b.g-a.g)*t, a.b + (b.b-a.b)*t, a.a + (b.a-a.a)*t) }

    // ---- Base color palette (theme-independent) ----
    // Navy
    readonly property color navy50: "#F3F6FC"
    readonly property color navy100: "#E7EDF9"
    readonly property color navy200: "#CDD9EE"
    readonly property color navy300: "#A8BADD"
    readonly property color navy400: "#7C95C3"
    readonly property color navy500: "#526D9E"
    readonly property color navy600: "#405784"
    readonly property color navy700: "#32456B"
    readonly property color navy800: "#253451"
    readonly property color navy900: "#12192B"
    readonly property color navy950: "#0B1020"
    // Gray
    readonly property color gray50: "#F7F9FC"
    readonly property color gray100: "#EEF2F6"
    readonly property color gray200: "#DDE3EB"
    readonly property color gray300: "#C4CDD9"
    readonly property color gray400: "#98A5B7"
    readonly property color gray500: "#6B798C"
    readonly property color gray600: "#536174"
    readonly property color gray700: "#3B4759"
    readonly property color gray800: "#2A3545"
    readonly property color gray900: "#1B2432"
    readonly property color gray950: "#101722"
    // Blue
    readonly property color blue50: "#EEF3FF"
    readonly property color blue100: "#DCE7FF"
    readonly property color blue200: "#BACFFF"
    readonly property color blue300: "#90ADFF"
    readonly property color blue400: "#638BFA"
    readonly property color blue500: "#345FE8"
    readonly property color blue600: "#284DCA"
    readonly property color blue700: "#2341AA"
    readonly property color blue800: "#233A85"
    readonly property color blue900: "#1C2D62"
    readonly property color blue950: "#121D42"
    // Gold
    readonly property color gold50: "#FFF9EA"
    readonly property color gold100: "#FFF0C9"
    readonly property color gold200: "#FBE0A0"
    readonly property color gold300: "#F1CC75"
    readonly property color gold400: "#E2B54D"
    readonly property color gold500: "#C99A36"
    readonly property color gold600: "#A77A20"
    readonly property color gold700: "#805B13"
    readonly property color gold800: "#65450E"
    readonly property color gold900: "#48300B"
    readonly property color gold950: "#2C1E08"
    // Cyan
    readonly property color cyan50: "#ECFEFF"
    readonly property color cyan100: "#CFFAFE"
    readonly property color cyan200: "#A5F3FC"
    readonly property color cyan300: "#67E8F9"
    readonly property color cyan400: "#22D3EE"
    readonly property color cyan500: "#06B6D4"
    readonly property color cyan600: "#0891B2"
    readonly property color cyan700: "#0E7490"
    readonly property color cyan800: "#155E75"
    readonly property color cyan900: "#164E63"
    readonly property color cyan950: "#083344"
    // Violet
    readonly property color violet50: "#F5F3FF"
    readonly property color violet100: "#EDE9FE"
    readonly property color violet200: "#DDD6FE"
    readonly property color violet300: "#C4B5FD"
    readonly property color violet400: "#A78BFA"
    readonly property color violet500: "#8B5CF6"
    readonly property color violet600: "#7C3AED"
    readonly property color violet700: "#6D28D9"
    readonly property color violet800: "#5B21B6"
    readonly property color violet900: "#4C1D95"
    readonly property color violet950: "#2E1065"
    // Indigo
    readonly property color indigo50: "#EEF2FF"
    readonly property color indigo100: "#E0E7FF"
    readonly property color indigo200: "#C7D2FE"
    readonly property color indigo300: "#A5B4FC"
    readonly property color indigo400: "#818CF8"
    readonly property color indigo500: "#6366F1"
    readonly property color indigo600: "#4F46E5"
    readonly property color indigo700: "#4338CA"
    readonly property color indigo800: "#3730A3"
    readonly property color indigo900: "#312E81"
    readonly property color indigo950: "#1E1B4B"
    // Green
    readonly property color green50: "#F0FDF4"
    readonly property color green100: "#DCFCE7"
    readonly property color green200: "#BBF7D0"
    readonly property color green300: "#86EFAC"
    readonly property color green400: "#4ADE80"
    readonly property color green500: "#22C55E"
    readonly property color green600: "#16A34A"
    readonly property color green700: "#15803D"
    readonly property color green800: "#166534"
    readonly property color green900: "#14532D"
    readonly property color green950: "#052E16"
    // Emerald
    readonly property color emerald50: "#ECFDF5"
    readonly property color emerald100: "#D1FAE5"
    readonly property color emerald200: "#A7F3D0"
    readonly property color emerald300: "#6EE7B7"
    readonly property color emerald400: "#34D399"
    readonly property color emerald500: "#10B981"
    readonly property color emerald600: "#059669"
    readonly property color emerald700: "#047857"
    readonly property color emerald800: "#065F46"
    readonly property color emerald900: "#064E3B"
    readonly property color emerald950: "#022C22"
    // Red
    readonly property color red50: "#FEF2F2"
    readonly property color red100: "#FEE2E2"
    readonly property color red200: "#FECACA"
    readonly property color red300: "#FCA5A5"
    readonly property color red400: "#F87171"
    readonly property color red500: "#EF4444"
    readonly property color red600: "#DC2626"
    readonly property color red700: "#B91C1C"
    readonly property color red800: "#991B1B"
    readonly property color red900: "#7F1D1D"
    readonly property color red950: "#450A0A"
    // Rose
    readonly property color rose50: "#FFF1F2"
    readonly property color rose100: "#FFE4E6"
    readonly property color rose200: "#FECDD3"
    readonly property color rose300: "#FDA4AF"
    readonly property color rose400: "#FB7185"
    readonly property color rose500: "#F43F5E"
    readonly property color rose600: "#E11D48"
    readonly property color rose700: "#BE123C"
    readonly property color rose800: "#9F1239"
    readonly property color rose900: "#881337"
    readonly property color rose950: "#4C0519"
    // Orange
    readonly property color orange50: "#FFF7ED"
    readonly property color orange100: "#FFEDD5"
    readonly property color orange200: "#FED7AA"
    readonly property color orange300: "#FDBA74"
    readonly property color orange400: "#FB923C"
    readonly property color orange500: "#F97316"
    readonly property color orange600: "#EA580C"
    readonly property color orange700: "#C2410C"
    readonly property color orange800: "#9A3412"
    readonly property color orange900: "#7C2D12"
    readonly property color orange950: "#431407"
    // Amber
    readonly property color amber50: "#FFFBEB"
    readonly property color amber100: "#FEF3C7"
    readonly property color amber200: "#FDE68A"
    readonly property color amber300: "#FCD34D"
    readonly property color amber400: "#FBBF24"
    readonly property color amber500: "#F59E0B"
    readonly property color amber600: "#D97706"
    readonly property color amber700: "#B45309"
    readonly property color amber800: "#92400E"
    readonly property color amber900: "#78350F"
    readonly property color amber950: "#451A03"
    // Pink
    readonly property color pink50: "#FDF2F8"
    readonly property color pink100: "#FCE7F3"
    readonly property color pink200: "#FBCFE8"
    readonly property color pink300: "#F9A8D4"
    readonly property color pink400: "#F472B6"
    readonly property color pink500: "#EC4899"
    readonly property color pink600: "#DB2777"
    readonly property color pink700: "#BE185D"
    readonly property color pink800: "#9D174D"
    readonly property color pink900: "#831843"
    readonly property color pink950: "#500724"
    // Purple
    readonly property color purple50: "#FAF5FF"
    readonly property color purple100: "#F3E8FF"
    readonly property color purple200: "#E9D5FF"
    readonly property color purple300: "#D8B4FE"
    readonly property color purple400: "#C084FC"
    readonly property color purple500: "#A855F7"
    readonly property color purple600: "#9333EA"
    readonly property color purple700: "#7E22CE"
    readonly property color purple800: "#6B21A8"
    readonly property color purple900: "#581C87"
    readonly property color purple950: "#3B0764"
    // Slate
    readonly property color slate50: "#F8FAFC"
    readonly property color slate100: "#F1F5F9"
    readonly property color slate200: "#E2E8F0"
    readonly property color slate300: "#CBD5E1"
    readonly property color slate400: "#94A3B8"
    readonly property color slate500: "#64748B"
    readonly property color slate600: "#475569"
    readonly property color slate700: "#334155"
    readonly property color slate800: "#1E293B"
    readonly property color slate900: "#0F172A"
    readonly property color slate950: "#020617"
    readonly property color navy850: "#171F32"
    readonly property color white: "#FFFFFF"
    readonly property color black: "#000000"
    readonly property color transparent: "#00000000"
    readonly property color pureNavy: "#080D18"
    readonly property color silver: "#C0CAD8"
    readonly property color platinum: "#E5E9F2"
    readonly property color graphite: "#303641"
    readonly property color bronze: "#A97142"
    readonly property color copper: "#B87333"
    readonly property color mint: "#74E8C5"
    readonly property color iceBlue: "#BEE6FF"
    readonly property color electricBlue: "#397CFF"
    readonly property color deepOcean: "#102D42"
    readonly property color lavender: "#C8B9F6"
    readonly property color warmWhite: "#FFFDF7"

    // Warm brand palette (theme-independent)
    // Charcoal
    readonly property color charcoal50: "#FAF8F5"
    readonly property color charcoal100: "#F0EDE8"
    readonly property color charcoal200: "#DCD7CF"
    readonly property color charcoal300: "#BEB7AB"
    readonly property color charcoal400: "#9C9487"
    readonly property color charcoal500: "#7C7468"
    readonly property color charcoal600: "#60594F"
    readonly property color charcoal700: "#484239"
    readonly property color charcoal800: "#332F29"
    readonly property color charcoal900: "#211E1A"
    readonly property color charcoal950: "#141210"
    // Ivory
    readonly property color ivory50: "#FFFCF5"
    readonly property color ivory100: "#FBF5E9"
    readonly property color ivory200: "#F4EAD6"
    readonly property color ivory300: "#E8DCC1"
    readonly property color ivory400: "#D7C7A7"
    readonly property color ivory500: "#B9A783"
    readonly property color ivory600: "#99845F"
    readonly property color ivory700: "#796747"
    readonly property color ivory800: "#5B4B34"
    readonly property color ivory900: "#403323"
    readonly property color ivory950: "#291F15"
    // Brass
    readonly property color brass50: "#FBF6E8"
    readonly property color brass100: "#F4E7C3"
    readonly property color brass200: "#E8D396"
    readonly property color brass300: "#D5B86B"
    readonly property color brass400: "#BC9C48"
    readonly property color brass500: "#A18236"
    readonly property color brass600: "#85682A"
    readonly property color brass700: "#695021"
    readonly property color brass800: "#503C19"
    readonly property color brass900: "#392A12"
    readonly property color brass950: "#241B0C"
    // Sand
    readonly property color sand50: "#FDFBF7"
    readonly property color sand100: "#F6F1E7"
    readonly property color sand200: "#EAE1D1"
    readonly property color sand300: "#D8CBB6"
    readonly property color sand400: "#C1B198"
    readonly property color sand500: "#A89A82"
    readonly property color sand600: "#8A7C67"
    readonly property color sand700: "#70624F"
    readonly property color sand800: "#574B3C"
    readonly property color sand900: "#3D3429"
    readonly property color sand950: "#28221B"
    readonly property color lionBlack: "#100E0C"
    readonly property color lionObsidian: "#191612"
    readonly property color lionPanel: "#211D17"
    readonly property color lionElevated: "#2B251C"
    readonly property color lionOutline: "#494033"
    readonly property color lionGold: "#D4AF37"
    readonly property color lionGoldBright: "#F4D77E"
    readonly property color lionGoldDeep: "#8C6418"
    readonly property color lionCream: "#F9F4E8"
    readonly property color lionWhite: "#FFFEFA"
    readonly property color lionSelection: "#3D3019"
    readonly property color lionGoldMuted: "#AA8541"

    // ---- Canonical semantic colors (live light/dark bindings) ----
    readonly property color brandPrimary: hasCustomAccent ? primary : tone(gold700, lionGold)
    readonly property color brandSecondary: secondary
    readonly property color brandHighlight: hasCustomAccent ? accent : tone(gold800, lionGoldBright)
    readonly property color background: paletteTone(lionCream, lionBlack, "#F3F3F3", "#0D0D0D", 0.045, 0.035)
    readonly property color backgroundAlt: paletteTone(ivory100, lionObsidian, "#EFEFEF", "#151515", 0.065, 0.055)
    readonly property color surface: paletteTone(lionWhite, lionPanel, "#FFFFFF", "#1B1B1B", 0.025, 0.065)
    readonly property color surfaceAlt: paletteTone(sand50, lionObsidian, "#F5F5F5", "#141414", 0.045, 0.055)
    readonly property color surfaceRaised: paletteTone(white, lionElevated, "#FFFFFF", "#252525", 0.055, 0.085)
    readonly property color surfaceSunken: paletteTone(sand100, black, "#EBEBEB", "#080808", 0.065, 0.025)
    readonly property color surfaceHover: paletteTone(ivory100, charcoal800, "#F0F0F0", "#303030", 0.085, 0.12)
    readonly property color surfacePressed: paletteTone(ivory200, charcoal700, "#E6E6E6", "#3B3B3B", 0.12, 0.15)
    readonly property color surfaceSelected: themedSurface(tone(gold100, lionSelection), 0.20)
    readonly property color surfaceActive: themedSurface(tone(gold50, lionSelection), 0.13)
    readonly property color controlSurface: hasCustomAccent
        ? paletteTone(ivory100, charcoal700, "#EAEAEA", "#343434", 0.10, 0.15)
        : tone(ivory100, charcoal700)
    readonly property color surfaceDisabled: paletteTone(charcoal100, lionObsidian, "#E5E5E5", "#191919", 0.035, 0.035)
    readonly property color surfaceInverted: paletteTone(lionObsidian, lionCream, "#191919", "#F4F4F4", 0.07, 0.06)
    readonly property color textPrimary: paletteTone(charcoal950, ivory50, "#151515", "#FAFAFA", 0.025, 0.015)
    readonly property color textSecondary: paletteTone(charcoal700, ivory200, "#424242", "#DEDEDE", 0.045, 0.04)
    readonly property color textTertiary: paletteTone(charcoal600, charcoal300, "#555555", "#BDBDBD", 0.04, 0.05)
    readonly property color textMuted: paletteTone(charcoal600, charcoal400, "#606060", "#A5A5A5", 0.04, 0.06)
    readonly property color textDisabled: paletteTone(charcoal500, charcoal500, "#929292", "#777777", 0.02, 0.02)
    readonly property color textInverted: paletteTone(ivory50, charcoal950, "#FAFAFA", "#151515", 0.015, 0.025)
    readonly property color textOnPrimary: hasCustomAccent ? (contrast(accent, white) >= contrast(accent, black) ? white : black) : tone(white, lionBlack)
    readonly property color textOnSecondary: hasCustomAccent ? (contrast(secondary, white) >= contrast(secondary, black) ? white : black) : tone(white, lionBlack)
    readonly property color textLink: themedColor(tone(gold700, gold300), 0)
    readonly property color textLinkHover: themedColor(tone(gold800, gold200), 0.10)
    readonly property color textPlaceholder: paletteTone(charcoal600, charcoal400, "#606060", "#AAAAAA", 0.04, 0.04)
    readonly property color primary: hasCustomAccent ? readableAccent(chosenAccent, surface) : tone(gold700, lionGold)
    readonly property color primaryHover: themedColor(tone(gold800, gold300), 0.10)
    readonly property color primaryPressed: themedColor(tone(gold900, gold200), 0.18)
    readonly property color primarySoft: themedSurface(tone(gold50, lionSelection), 0.16)
    readonly property color primaryBorder: themedColor(tone(gold600, gold500), 0)
    readonly property color secondary: themedColor(tone(brass700, brass300), 0.12)
    readonly property color secondaryHover: themedColor(tone(brass800, brass200), 0.20)
    readonly property color secondaryPressed: themedColor(tone(brass900, brass100), 0.25)
    readonly property color secondarySoft: themedSurface(tone(brass50, brass950), 0.12)
    readonly property color accent: hasCustomAccent ? readableAccent(chosenAccent, surface) : tone(gold800, lionGoldBright)
    readonly property color accentHover: hasCustomAccent ? mix(accent, luminance(textOnPrimary) > 0.5 ? black : white, 0.10) : tone(gold900, gold200)
    readonly property color accentPressed: hasCustomAccent ? mix(accent, luminance(textOnPrimary) > 0.5 ? black : white, 0.18) : tone(gold950, gold100)
    readonly property color accentSoft: themedSurface(tone(gold100, gold950), 0.18)
    readonly property color border: paletteTone(sand300, lionOutline, "#C8C8C8", "#484848", 0.12, 0.12)
    readonly property color borderStrong: paletteTone(charcoal500, charcoal500, "#858585", "#777777", 0.1, 0.1)
    readonly property color borderSubtle: paletteTone(sand200, charcoal800, "#DDDDDD", "#353535", 0.08, 0.08)
    readonly property color divider: paletteTone(sand200, lionOutline, "#DDDDDD", "#414141", 0.08, 0.1)
    readonly property color focusRing: themedColor(tone(gold700, gold300), 0)
    readonly property color selectionBackground: themedSurface(tone(gold100, lionSelection), 0.20)
    readonly property color selectionText: hasCustomAccent ? textPrimary : tone(gold900, gold200)
    readonly property color success: tone(green700, green300)
    readonly property color successHover: tone(green800, green200)
    readonly property color successSoft: tone(green50, green950)
    readonly property color successBorder: tone(green600, green500)
    readonly property color warning: tone(amber800, amber300)
    readonly property color warningHover: tone(amber900, amber200)
    readonly property color warningSoft: tone(amber50, amber950)
    readonly property color warningBorder: tone(amber600, amber500)
    readonly property color danger: tone(red700, red300)
    readonly property color dangerHover: tone(red800, red200)
    readonly property color dangerSoft: tone(red50, red950)
    readonly property color dangerBorder: tone(red600, red500)
    readonly property color info: tone(blue700, blue300)
    readonly property color infoHover: tone(blue800, blue200)
    readonly property color infoSoft: tone(blue50, blue950)
    readonly property color infoBorder: tone(blue600, blue500)
    readonly property color iconPrimary: paletteTone(charcoal900, charcoal100, "#202020", "#EAEAEA", 0.03, 0.03)
    readonly property color iconSecondary: paletteTone(charcoal700, charcoal300, "#454545", "#C3C3C3", 0.04, 0.04)
    readonly property color iconMuted: paletteTone(charcoal600, charcoal400, "#606060", "#A5A5A5", 0.04, 0.04)
    readonly property color iconDisabled: paletteTone(charcoal400, charcoal600, "#A0A0A0", "#686868", 0.02, 0.02)
    readonly property color iconActive: themedColor(tone(gold700, gold300), 0)
    readonly property color iconOnPrimary: textOnPrimary
    readonly property color favorite: themedColor(tone(gold700, lionGoldBright), 0)
    readonly property color favoriteSoft: themedSurface(tone(gold100, lionSelection), 0.18)
    readonly property color rating: themedColor(tone(gold700, lionGoldBright), 0)
    readonly property color ratingInactive: tone(charcoal400, charcoal600)
    readonly property color trackPlaying: themedColor(tone(gold700, gold300), 0)
    readonly property color trackPlayingBackground: themedSurface(tone(gold50, lionSelection), 0.16)
    readonly property color trackUnavailable: tone(charcoal600, charcoal500)
    readonly property color progressTrack: paletteTone(sand300, lionOutline, "#D1D1D1", "#454545", 0.12, 0.12)
    readonly property color progressFill: primary
    readonly property color progressBuffer: themedSurface(tone(gold200, brass800), 0.45)
    readonly property color sliderHandle: primary
    readonly property color sliderHandleHover: primaryHover
    readonly property color scrollHandle: paletteTone(charcoal400, charcoal500, "#999999", "#777777", 0.1, 0.1)
    readonly property color scrollHandleHover: paletteTone(charcoal600, charcoal400, "#666666", "#AAAAAA", 0.1, 0.1)
    readonly property color scrollTrack: paletteTone(charcoal100, charcoal900, "#E9E9E9", "#181818", 0.035, 0.05)
    readonly property color skeletonBase: paletteTone(charcoal200, charcoal800, "#E5E5E5", "#303030", 0.05, 0.05)
    readonly property color skeletonHighlight: paletteTone(charcoal100, charcoal700, "#F3F3F3", "#404040", 0.05, 0.05)
    readonly property color shimmer: paletteTone(charcoal50, charcoal600, "#FAFAFA", "#505050", 0.04, 0.04)
    readonly property color visualizerPrimary: spectrumMiddle
    readonly property color visualizerSecondary: spectrumBase
    readonly property color visualizerPeak: spectrumTip
    readonly property color visualizerLow: spectrumBase
    readonly property color visualizerMid: spectrumMiddle
    readonly property color visualizerHigh: spectrumTip
    readonly property color waveformInactive: paletteTone(charcoal300, charcoal600, "#B8B8B8", "#565656", 0.1, 0.1)
    readonly property color waveformActive: spectrumMiddle
    readonly property color waveformPeak: spectrumTip
    readonly property color lyricsCurrent: themedColor(tone(gold700, gold200), 0)
    readonly property color lyricsPast: tone(charcoal700, charcoal300)
    readonly property color lyricsFuture: tone(charcoal600, charcoal400)
    readonly property color lyricsTranslation: tone(charcoal600, charcoal400)
    readonly property color lyricsKaraoke: themedColor(tone(gold800, lionGoldBright), 0)
    readonly property color artworkPlaceholderStart: themedSurface(tone(gold100, lionSelection), 0.18)
    readonly property color artworkPlaceholderEnd: paletteTone(ivory200, lionBlack, "#E6E6E6", "#101010", 0.1, 0.07)
    readonly property color artworkPlaceholderIcon: themedColor(tone(gold700, gold300), 0)
    readonly property color chartGrid: paletteTone(charcoal200, charcoal700, "#DDDDDD", "#414141", 0.06, 0.06)
    readonly property color chartLabel: paletteTone(charcoal700, charcoal300, "#454545", "#C3C3C3", 0.04, 0.04)
    readonly property color chart1: hasCustomAccent ? primary : tone(gold700, lionGold)
    readonly property color chart2: tone(violet600, violet400)
    readonly property color chart3: tone(cyan700, cyan400)
    readonly property color chart4: tone(emerald700, emerald400)
    readonly property color chart5: tone(amber700, amber400)
    readonly property color chart6: tone(rose600, rose400)
    readonly property color chart7: tone(indigo600, indigo400)
    readonly property color chart8: tone(orange700, orange400)
    readonly property color qualityLossless: tone(emerald700, emerald300)
    readonly property color qualityHigh: themedColor(tone(gold700, gold300), 0)
    readonly property color qualityStandard: tone(charcoal700, charcoal300)
    readonly property color qualityLow: tone(amber800, amber300)
    readonly property color explicitContent: tone(charcoal700, charcoal300)
    readonly property color liveIndicator: tone(red700, red400)
    readonly property color offlineIndicator: tone(charcoal600, charcoal400)
    readonly property color onlineIndicator: tone(green700, green300)
    readonly property color networkActivity: themedColor(tone(brass700, brass300), 0)
    readonly property color queueDropIndicator: focusRing
    readonly property color albumGradientStart: themedSurface(tone(gold100, lionSelection), 0.18)
    readonly property color albumGradientEnd: background
    readonly property color artistGradientStart: themedSurface(tone(brass100, brass950), 0.18)
    readonly property color artistGradientEnd: background
    readonly property color neutralBadgeBackground: paletteTone(charcoal100, charcoal700, "#E8E8E8", "#383838", 0.08, 0.08)
    readonly property color neutralBadgeText: paletteTone(charcoal700, charcoal200, "#454545", "#D5D5D5", 0.04, 0.04)
    readonly property color notificationDot: tone(red600, red400)
    readonly property color emptyStateIcon: tone(charcoal500, charcoal400)
    readonly property color codeBackground: paletteTone(charcoal100, charcoal900, "#E8E8E8", "#151515", 0.05, 0.05)
    readonly property color codeText: paletteTone(charcoal900, charcoal100, "#202020", "#EAEAEA", 0.03, 0.03)
    readonly property color overlay: withAlpha(black, isDark ? 0.65 : 0.42)
    readonly property color scrim: withAlpha(black, 0.48)
    readonly property color shadow: withAlpha(black, isDark ? 0.50 : 0.16)
    readonly property color shadowStrong: withAlpha(black, isDark ? 0.75 : 0.28)
    readonly property color glow: withAlpha(primary, 0.25)
    readonly property color glassSurface: withAlpha(surface, 0.92)
    readonly property color glassBorder: withAlpha(border, 0.72)
    readonly property color artworkOverlay: withAlpha(black, 0.48)
    readonly property color artworkOverlayText: white
    readonly property color artworkGradientStart: withAlpha(black, 0.0)
    readonly property color artworkGradientEnd: withAlpha(black, 0.82)
    readonly property color onArtworkPrimary: white
    readonly property color onArtworkSecondary: charcoal200
    readonly property color activeArtworkAccent: artworkAccentEnabled ? artworkAccentColor : primary
    readonly property color accessibleText: highContrast ? tone(black, white) : textPrimary
    readonly property color accessibleBorder: highContrast ? borderStrong : border
    readonly property color accessibleFocus: highContrast ? (hasCustomAccent ? accent : tone(gold900, gold100)) : focusRing
    readonly property color ripple: withAlpha(primary, 0.15)
    readonly property color clearColor: transparent
    readonly property color playerHighlight: withAlpha(primary, 0.12)
    readonly property color invertedAction: themedColor(tone(gold200, gold800), 0)

    // Brand-specific semantic extensions
    readonly property color goldGlow: withAlpha(hasCustomAccent ? primary : lionGold, isDark ? 0.24 : 0.12)
    readonly property color goldBorder: themedColor(tone(gold600, gold500), 0)
    readonly property color premiumBackground: themedSurface(tone(gold50, lionSelection), 0.16)
    readonly property color premiumForeground: themedColor(tone(gold800, lionGoldBright), 0)
    readonly property color brandMetalStart: themedColor(tone(gold700, gold200), 0.15)
    readonly property color brandMetalMiddle: themedColor(tone(gold600, lionGold), 0)
    readonly property color brandMetalEnd: spectrumShade(tone(gold800, gold600), 0.32)
    readonly property color switchThumb: paletteTone(white, ivory50, "#FFFFFF", "#F5F5F5", 0.01, 0.01)
    readonly property color switchActiveThumb: textOnPrimary

    // ---- YoungLion brand aliases ----
    property alias brandGold: root.lionGold
    property alias brandGoldBright: root.lionGoldBright
    property alias brandGoldDeep: root.lionGoldDeep
    property alias brandBlack: root.lionBlack
    property alias brandCream: root.lionCream
    property alias brandGoldGlow: root.goldGlow
    property alias brandGoldBorder: root.goldBorder
    property alias premiumBadgeBackground: root.premiumBackground
    property alias premiumBadgeText: root.premiumForeground
    property alias logoGradientStart: root.brandMetalStart
    property alias logoGradientMiddle: root.brandMetalMiddle
    property alias logoGradientEnd: root.brandMetalEnd
    property alias switchOnHandle: root.switchActiveThumb

    // ---- General compatibility aliases ----
    property alias backgroundColor: root.background
    property alias appBackground: root.background
    property alias windowColor: root.background
    property alias windowBackground: root.background
    property alias pageBackground: root.background
    property alias mainColor: root.primary
    property alias primaryColor: root.primary
    property alias secondaryColor: root.secondary
    property alias accentColor: root.accent
    property alias brandColor: root.brandPrimary
    property alias textColor: root.textPrimary
    property alias foregroundColor: root.textPrimary
    property alias foreground: root.textPrimary
    property alias secondaryTextColor: root.textSecondary
    property alias mutedTextColor: root.textMuted
    property alias disabledTextColor: root.textDisabled
    property alias placeholderTextColor: root.textPlaceholder
    property alias borderColor: root.border
    property alias dividerColor: root.divider
    property alias separatorColor: root.divider
    property alias surfaceColor: root.surface
    property alias cardColor: root.surfaceRaised
    property alias panelColor: root.surface
    property alias hoverColor: root.surfaceHover
    property alias pressedColor: root.surfacePressed
    property alias selectedColor: root.surfaceSelected
    property alias disabledColor: root.surfaceDisabled
    property alias highlightColor: root.selectionBackground
    property alias error: root.danger
    property alias errorColor: root.danger
    property alias successColor: root.success
    property alias warningColor: root.warning
    property alias infoColor: root.info
    property alias iconColor: root.iconPrimary
    property alias focusColor: root.focusRing
    property alias overlayColor: root.overlay
    property alias shadowColor: root.shadow
    property alias linkColor: root.textLink
    property alias transparentColor: root.transparent
    property alias heartColor: root.favorite
    property alias starColor: root.rating

    // ---- Panel component aliases ----
    // sidebar
    property alias sidebarBackground: root.surface
    property alias sidebarBorder: root.border
    property alias sidebarTitle: root.textPrimary
    property alias sidebarSubtitle: root.textSecondary
    property alias sidebarText: root.textPrimary
    property alias sidebarMutedText: root.textMuted
    property alias sidebarIcon: root.iconSecondary
    property alias sidebarDivider: root.divider
    property alias sidebarHover: root.surfaceHover
    property alias sidebarSelected: root.surfaceSelected
    // toolbar
    property alias toolbarBackground: root.surface
    property alias toolbarBorder: root.border
    property alias toolbarTitle: root.textPrimary
    property alias toolbarSubtitle: root.textSecondary
    property alias toolbarText: root.textPrimary
    property alias toolbarMutedText: root.textMuted
    property alias toolbarIcon: root.iconSecondary
    property alias toolbarDivider: root.divider
    property alias toolbarHover: root.surfaceHover
    property alias toolbarSelected: root.surfaceSelected
    // titleBar
    property alias titleBarBackground: root.surface
    property alias titleBarBorder: root.border
    property alias titleBarTitle: root.textPrimary
    property alias titleBarSubtitle: root.textSecondary
    property alias titleBarText: root.textPrimary
    property alias titleBarMutedText: root.textMuted
    property alias titleBarIcon: root.iconSecondary
    property alias titleBarDivider: root.divider
    property alias titleBarHover: root.surfaceHover
    property alias titleBarSelected: root.surfaceSelected
    // menuBar
    property alias menuBarBackground: root.surface
    property alias menuBarBorder: root.border
    property alias menuBarTitle: root.textPrimary
    property alias menuBarSubtitle: root.textSecondary
    property alias menuBarText: root.textPrimary
    property alias menuBarMutedText: root.textMuted
    property alias menuBarIcon: root.iconSecondary
    property alias menuBarDivider: root.divider
    property alias menuBarHover: root.surfaceHover
    property alias menuBarSelected: root.surfaceSelected
    // statusBar
    property alias statusBarBackground: root.surface
    property alias statusBarBorder: root.border
    property alias statusBarTitle: root.textPrimary
    property alias statusBarSubtitle: root.textSecondary
    property alias statusBarText: root.textPrimary
    property alias statusBarMutedText: root.textMuted
    property alias statusBarIcon: root.iconSecondary
    property alias statusBarDivider: root.divider
    property alias statusBarHover: root.surfaceHover
    property alias statusBarSelected: root.surfaceSelected
    // bottomBar
    property alias bottomBarBackground: root.surface
    property alias bottomBarBorder: root.border
    property alias bottomBarTitle: root.textPrimary
    property alias bottomBarSubtitle: root.textSecondary
    property alias bottomBarText: root.textPrimary
    property alias bottomBarMutedText: root.textMuted
    property alias bottomBarIcon: root.iconSecondary
    property alias bottomBarDivider: root.divider
    property alias bottomBarHover: root.surfaceHover
    property alias bottomBarSelected: root.surfaceSelected
    // playerBar
    property alias playerBarBackground: root.surface
    property alias playerBarBorder: root.border
    property alias playerBarTitle: root.textPrimary
    property alias playerBarSubtitle: root.textSecondary
    property alias playerBarText: root.textPrimary
    property alias playerBarMutedText: root.textMuted
    property alias playerBarIcon: root.iconSecondary
    property alias playerBarDivider: root.divider
    property alias playerBarHover: root.surfaceHover
    property alias playerBarSelected: root.surfaceSelected
    // nowPlaying
    property alias nowPlayingBackground: root.surface
    property alias nowPlayingBorder: root.border
    property alias nowPlayingTitle: root.textPrimary
    property alias nowPlayingSubtitle: root.textSecondary
    property alias nowPlayingText: root.textPrimary
    property alias nowPlayingMutedText: root.textMuted
    property alias nowPlayingIcon: root.iconSecondary
    property alias nowPlayingDivider: root.divider
    property alias nowPlayingHover: root.surfaceHover
    property alias nowPlayingSelected: root.surfaceSelected
    // miniPlayer
    property alias miniPlayerBackground: root.surface
    property alias miniPlayerBorder: root.border
    property alias miniPlayerTitle: root.textPrimary
    property alias miniPlayerSubtitle: root.textSecondary
    property alias miniPlayerText: root.textPrimary
    property alias miniPlayerMutedText: root.textMuted
    property alias miniPlayerIcon: root.iconSecondary
    property alias miniPlayerDivider: root.divider
    property alias miniPlayerHover: root.surfaceHover
    property alias miniPlayerSelected: root.surfaceSelected
    // queuePanel
    property alias queuePanelBackground: root.surface
    property alias queuePanelBorder: root.border
    property alias queuePanelTitle: root.textPrimary
    property alias queuePanelSubtitle: root.textSecondary
    property alias queuePanelText: root.textPrimary
    property alias queuePanelMutedText: root.textMuted
    property alias queuePanelIcon: root.iconSecondary
    property alias queuePanelDivider: root.divider
    property alias queuePanelHover: root.surfaceHover
    property alias queuePanelSelected: root.surfaceSelected
    // lyricsPanel
    property alias lyricsPanelBackground: root.surface
    property alias lyricsPanelBorder: root.border
    property alias lyricsPanelTitle: root.textPrimary
    property alias lyricsPanelSubtitle: root.textSecondary
    property alias lyricsPanelText: root.textPrimary
    property alias lyricsPanelMutedText: root.textMuted
    property alias lyricsPanelIcon: root.iconSecondary
    property alias lyricsPanelDivider: root.divider
    property alias lyricsPanelHover: root.surfaceHover
    property alias lyricsPanelSelected: root.surfaceSelected
    // equalizerPanel
    property alias equalizerPanelBackground: root.surface
    property alias equalizerPanelBorder: root.border
    property alias equalizerPanelTitle: root.textPrimary
    property alias equalizerPanelSubtitle: root.textSecondary
    property alias equalizerPanelText: root.textPrimary
    property alias equalizerPanelMutedText: root.textMuted
    property alias equalizerPanelIcon: root.iconSecondary
    property alias equalizerPanelDivider: root.divider
    property alias equalizerPanelHover: root.surfaceHover
    property alias equalizerPanelSelected: root.surfaceSelected
    // libraryPanel
    property alias libraryPanelBackground: root.surface
    property alias libraryPanelBorder: root.border
    property alias libraryPanelTitle: root.textPrimary
    property alias libraryPanelSubtitle: root.textSecondary
    property alias libraryPanelText: root.textPrimary
    property alias libraryPanelMutedText: root.textMuted
    property alias libraryPanelIcon: root.iconSecondary
    property alias libraryPanelDivider: root.divider
    property alias libraryPanelHover: root.surfaceHover
    property alias libraryPanelSelected: root.surfaceSelected
    // settingsPanel
    property alias settingsPanelBackground: root.surface
    property alias settingsPanelBorder: root.border
    property alias settingsPanelTitle: root.textPrimary
    property alias settingsPanelSubtitle: root.textSecondary
    property alias settingsPanelText: root.textPrimary
    property alias settingsPanelMutedText: root.textMuted
    property alias settingsPanelIcon: root.iconSecondary
    property alias settingsPanelDivider: root.divider
    property alias settingsPanelHover: root.surfaceHover
    property alias settingsPanelSelected: root.surfaceSelected
    // searchPanel
    property alias searchPanelBackground: root.surface
    property alias searchPanelBorder: root.border
    property alias searchPanelTitle: root.textPrimary
    property alias searchPanelSubtitle: root.textSecondary
    property alias searchPanelText: root.textPrimary
    property alias searchPanelMutedText: root.textMuted
    property alias searchPanelIcon: root.iconSecondary
    property alias searchPanelDivider: root.divider
    property alias searchPanelHover: root.surfaceHover
    property alias searchPanelSelected: root.surfaceSelected
    // detailsPanel
    property alias detailsPanelBackground: root.surface
    property alias detailsPanelBorder: root.border
    property alias detailsPanelTitle: root.textPrimary
    property alias detailsPanelSubtitle: root.textSecondary
    property alias detailsPanelText: root.textPrimary
    property alias detailsPanelMutedText: root.textMuted
    property alias detailsPanelIcon: root.iconSecondary
    property alias detailsPanelDivider: root.divider
    property alias detailsPanelHover: root.surfaceHover
    property alias detailsPanelSelected: root.surfaceSelected
    // metadataPanel
    property alias metadataPanelBackground: root.surface
    property alias metadataPanelBorder: root.border
    property alias metadataPanelTitle: root.textPrimary
    property alias metadataPanelSubtitle: root.textSecondary
    property alias metadataPanelText: root.textPrimary
    property alias metadataPanelMutedText: root.textMuted
    property alias metadataPanelIcon: root.iconSecondary
    property alias metadataPanelDivider: root.divider
    property alias metadataPanelHover: root.surfaceHover
    property alias metadataPanelSelected: root.surfaceSelected
    // downloadPanel
    property alias downloadPanelBackground: root.surface
    property alias downloadPanelBorder: root.border
    property alias downloadPanelTitle: root.textPrimary
    property alias downloadPanelSubtitle: root.textSecondary
    property alias downloadPanelText: root.textPrimary
    property alias downloadPanelMutedText: root.textMuted
    property alias downloadPanelIcon: root.iconSecondary
    property alias downloadPanelDivider: root.divider
    property alias downloadPanelHover: root.surfaceHover
    property alias downloadPanelSelected: root.surfaceSelected
    // historyPanel
    property alias historyPanelBackground: root.surface
    property alias historyPanelBorder: root.border
    property alias historyPanelTitle: root.textPrimary
    property alias historyPanelSubtitle: root.textSecondary
    property alias historyPanelText: root.textPrimary
    property alias historyPanelMutedText: root.textMuted
    property alias historyPanelIcon: root.iconSecondary
    property alias historyPanelDivider: root.divider
    property alias historyPanelHover: root.surfaceHover
    property alias historyPanelSelected: root.surfaceSelected
    // audioOutputPanel
    property alias audioOutputPanelBackground: root.surface
    property alias audioOutputPanelBorder: root.border
    property alias audioOutputPanelTitle: root.textPrimary
    property alias audioOutputPanelSubtitle: root.textSecondary
    property alias audioOutputPanelText: root.textPrimary
    property alias audioOutputPanelMutedText: root.textMuted
    property alias audioOutputPanelIcon: root.iconSecondary
    property alias audioOutputPanelDivider: root.divider
    property alias audioOutputPanelHover: root.surfaceHover
    property alias audioOutputPanelSelected: root.surfaceSelected
    // castPanel
    property alias castPanelBackground: root.surface
    property alias castPanelBorder: root.border
    property alias castPanelTitle: root.textPrimary
    property alias castPanelSubtitle: root.textSecondary
    property alias castPanelText: root.textPrimary
    property alias castPanelMutedText: root.textMuted
    property alias castPanelIcon: root.iconSecondary
    property alias castPanelDivider: root.divider
    property alias castPanelHover: root.surfaceHover
    property alias castPanelSelected: root.surfaceSelected
    // sleepTimerPanel
    property alias sleepTimerPanelBackground: root.surface
    property alias sleepTimerPanelBorder: root.border
    property alias sleepTimerPanelTitle: root.textPrimary
    property alias sleepTimerPanelSubtitle: root.textSecondary
    property alias sleepTimerPanelText: root.textPrimary
    property alias sleepTimerPanelMutedText: root.textMuted
    property alias sleepTimerPanelIcon: root.iconSecondary
    property alias sleepTimerPanelDivider: root.divider
    property alias sleepTimerPanelHover: root.surfaceHover
    property alias sleepTimerPanelSelected: root.surfaceSelected
    // fullScreenPlayer
    property alias fullScreenPlayerBackground: root.background
    property alias fullScreenPlayerBorder: root.border
    property alias fullScreenPlayerTitle: root.textPrimary
    property alias fullScreenPlayerSubtitle: root.textSecondary
    property alias fullScreenPlayerText: root.textPrimary
    property alias fullScreenPlayerMutedText: root.textMuted
    property alias fullScreenPlayerIcon: root.iconPrimary
    property alias fullScreenPlayerDivider: root.divider
    property alias fullScreenPlayerHover: root.surfaceHover
    property alias fullScreenPlayerSelected: root.surfaceSelected
    // popover
    property alias popoverBackground: root.surface
    property alias popoverBorder: root.border
    property alias popoverTitle: root.textPrimary
    property alias popoverSubtitle: root.textSecondary
    property alias popoverText: root.textPrimary
    property alias popoverMutedText: root.textMuted
    property alias popoverIcon: root.iconSecondary
    property alias popoverDivider: root.divider
    property alias popoverHover: root.surfaceHover
    property alias popoverSelected: root.surfaceSelected
    // dialog
    property alias dialogBackground: root.surface
    property alias dialogBorder: root.border
    property alias dialogTitle: root.textPrimary
    property alias dialogSubtitle: root.textSecondary
    property alias dialogText: root.textPrimary
    property alias dialogMutedText: root.textMuted
    property alias dialogIcon: root.iconSecondary
    property alias dialogDivider: root.divider
    property alias dialogHover: root.surfaceHover
    property alias dialogSelected: root.surfaceSelected
    // drawer
    property alias drawerBackground: root.surface
    property alias drawerBorder: root.border
    property alias drawerTitle: root.textPrimary
    property alias drawerSubtitle: root.textSecondary
    property alias drawerText: root.textPrimary
    property alias drawerMutedText: root.textMuted
    property alias drawerIcon: root.iconSecondary
    property alias drawerDivider: root.divider
    property alias drawerHover: root.surfaceHover
    property alias drawerSelected: root.surfaceSelected
    // sheet
    property alias sheetBackground: root.surface
    property alias sheetBorder: root.border
    property alias sheetTitle: root.textPrimary
    property alias sheetSubtitle: root.textSecondary
    property alias sheetText: root.textPrimary
    property alias sheetMutedText: root.textMuted
    property alias sheetIcon: root.iconSecondary
    property alias sheetDivider: root.divider
    property alias sheetHover: root.surfaceHover
    property alias sheetSelected: root.surfaceSelected
    // tooltip
    property alias tooltipBackground: root.surfaceInverted
    property alias tooltipBorder: root.border
    property alias tooltipTitle: root.textInverted
    property alias tooltipSubtitle: root.textInverted
    property alias tooltipText: root.textInverted
    property alias tooltipMutedText: root.textInverted
    property alias tooltipIcon: root.textInverted
    property alias tooltipDivider: root.divider
    property alias tooltipHover: root.surfaceHover
    property alias tooltipSelected: root.surfaceSelected
    // toast
    property alias toastBackground: root.surface
    property alias toastBorder: root.border
    property alias toastTitle: root.textPrimary
    property alias toastSubtitle: root.textSecondary
    property alias toastText: root.textPrimary
    property alias toastMutedText: root.textMuted
    property alias toastIcon: root.iconSecondary
    property alias toastDivider: root.divider
    property alias toastHover: root.surfaceHover
    property alias toastSelected: root.surfaceSelected
    // contextMenu
    property alias contextMenuBackground: root.surface
    property alias contextMenuBorder: root.border
    property alias contextMenuTitle: root.textPrimary
    property alias contextMenuSubtitle: root.textSecondary
    property alias contextMenuText: root.textPrimary
    property alias contextMenuMutedText: root.textMuted
    property alias contextMenuIcon: root.iconSecondary
    property alias contextMenuDivider: root.divider
    property alias contextMenuHover: root.surfaceHover
    property alias contextMenuSelected: root.surfaceSelected
    // notificationPanel
    property alias notificationPanelBackground: root.surface
    property alias notificationPanelBorder: root.border
    property alias notificationPanelTitle: root.textPrimary
    property alias notificationPanelSubtitle: root.textSecondary
    property alias notificationPanelText: root.textPrimary
    property alias notificationPanelMutedText: root.textMuted
    property alias notificationPanelIcon: root.iconSecondary
    property alias notificationPanelDivider: root.divider
    property alias notificationPanelHover: root.surfaceHover
    property alias notificationPanelSelected: root.surfaceSelected

    // ---- Row component aliases ----
    // trackRow
    property alias trackRowBackground: root.surface
    property alias trackRowHover: root.surfaceHover
    property alias trackRowPressed: root.surfacePressed
    property alias trackRowSelected: root.surfaceSelected
    property alias trackRowDisabled: root.surfaceDisabled
    property alias trackRowTitle: root.textPrimary
    property alias trackRowSubtitle: root.textSecondary
    property alias trackRowMutedText: root.textMuted
    property alias trackRowDisabledText: root.textDisabled
    property alias trackRowIcon: root.iconSecondary
    property alias trackRowActiveIcon: root.trackPlaying
    property alias trackRowBorder: root.borderSubtle
    property alias trackRowDivider: root.divider
    property alias trackRowFocus: root.focusRing
    // queueRow
    property alias queueRowBackground: root.surface
    property alias queueRowHover: root.surfaceHover
    property alias queueRowPressed: root.surfacePressed
    property alias queueRowSelected: root.surfaceSelected
    property alias queueRowDisabled: root.surfaceDisabled
    property alias queueRowTitle: root.textPrimary
    property alias queueRowSubtitle: root.textSecondary
    property alias queueRowMutedText: root.textMuted
    property alias queueRowDisabledText: root.textDisabled
    property alias queueRowIcon: root.iconSecondary
    property alias queueRowActiveIcon: root.trackPlaying
    property alias queueRowBorder: root.borderSubtle
    property alias queueRowDivider: root.divider
    property alias queueRowFocus: root.focusRing
    // playlistRow
    property alias playlistRowBackground: root.surface
    property alias playlistRowHover: root.surfaceHover
    property alias playlistRowPressed: root.surfacePressed
    property alias playlistRowSelected: root.surfaceSelected
    property alias playlistRowDisabled: root.surfaceDisabled
    property alias playlistRowTitle: root.textPrimary
    property alias playlistRowSubtitle: root.textSecondary
    property alias playlistRowMutedText: root.textMuted
    property alias playlistRowDisabledText: root.textDisabled
    property alias playlistRowIcon: root.iconSecondary
    property alias playlistRowActiveIcon: root.iconActive
    property alias playlistRowBorder: root.borderSubtle
    property alias playlistRowDivider: root.divider
    property alias playlistRowFocus: root.focusRing
    // albumRow
    property alias albumRowBackground: root.surface
    property alias albumRowHover: root.surfaceHover
    property alias albumRowPressed: root.surfacePressed
    property alias albumRowSelected: root.surfaceSelected
    property alias albumRowDisabled: root.surfaceDisabled
    property alias albumRowTitle: root.textPrimary
    property alias albumRowSubtitle: root.textSecondary
    property alias albumRowMutedText: root.textMuted
    property alias albumRowDisabledText: root.textDisabled
    property alias albumRowIcon: root.iconSecondary
    property alias albumRowActiveIcon: root.iconActive
    property alias albumRowBorder: root.borderSubtle
    property alias albumRowDivider: root.divider
    property alias albumRowFocus: root.focusRing
    // artistRow
    property alias artistRowBackground: root.surface
    property alias artistRowHover: root.surfaceHover
    property alias artistRowPressed: root.surfacePressed
    property alias artistRowSelected: root.surfaceSelected
    property alias artistRowDisabled: root.surfaceDisabled
    property alias artistRowTitle: root.textPrimary
    property alias artistRowSubtitle: root.textSecondary
    property alias artistRowMutedText: root.textMuted
    property alias artistRowDisabledText: root.textDisabled
    property alias artistRowIcon: root.iconSecondary
    property alias artistRowActiveIcon: root.iconActive
    property alias artistRowBorder: root.borderSubtle
    property alias artistRowDivider: root.divider
    property alias artistRowFocus: root.focusRing
    // genreRow
    property alias genreRowBackground: root.surface
    property alias genreRowHover: root.surfaceHover
    property alias genreRowPressed: root.surfacePressed
    property alias genreRowSelected: root.surfaceSelected
    property alias genreRowDisabled: root.surfaceDisabled
    property alias genreRowTitle: root.textPrimary
    property alias genreRowSubtitle: root.textSecondary
    property alias genreRowMutedText: root.textMuted
    property alias genreRowDisabledText: root.textDisabled
    property alias genreRowIcon: root.iconSecondary
    property alias genreRowActiveIcon: root.iconActive
    property alias genreRowBorder: root.borderSubtle
    property alias genreRowDivider: root.divider
    property alias genreRowFocus: root.focusRing
    // folderRow
    property alias folderRowBackground: root.surface
    property alias folderRowHover: root.surfaceHover
    property alias folderRowPressed: root.surfacePressed
    property alias folderRowSelected: root.surfaceSelected
    property alias folderRowDisabled: root.surfaceDisabled
    property alias folderRowTitle: root.textPrimary
    property alias folderRowSubtitle: root.textSecondary
    property alias folderRowMutedText: root.textMuted
    property alias folderRowDisabledText: root.textDisabled
    property alias folderRowIcon: root.iconSecondary
    property alias folderRowActiveIcon: root.iconActive
    property alias folderRowBorder: root.borderSubtle
    property alias folderRowDivider: root.divider
    property alias folderRowFocus: root.focusRing
    // searchResultRow
    property alias searchResultRowBackground: root.surface
    property alias searchResultRowHover: root.surfaceHover
    property alias searchResultRowPressed: root.surfacePressed
    property alias searchResultRowSelected: root.surfaceSelected
    property alias searchResultRowDisabled: root.surfaceDisabled
    property alias searchResultRowTitle: root.textPrimary
    property alias searchResultRowSubtitle: root.textSecondary
    property alias searchResultRowMutedText: root.textMuted
    property alias searchResultRowDisabledText: root.textDisabled
    property alias searchResultRowIcon: root.iconSecondary
    property alias searchResultRowActiveIcon: root.iconActive
    property alias searchResultRowBorder: root.borderSubtle
    property alias searchResultRowDivider: root.divider
    property alias searchResultRowFocus: root.focusRing
    // historyRow
    property alias historyRowBackground: root.surface
    property alias historyRowHover: root.surfaceHover
    property alias historyRowPressed: root.surfacePressed
    property alias historyRowSelected: root.surfaceSelected
    property alias historyRowDisabled: root.surfaceDisabled
    property alias historyRowTitle: root.textPrimary
    property alias historyRowSubtitle: root.textSecondary
    property alias historyRowMutedText: root.textMuted
    property alias historyRowDisabledText: root.textDisabled
    property alias historyRowIcon: root.iconSecondary
    property alias historyRowActiveIcon: root.iconActive
    property alias historyRowBorder: root.borderSubtle
    property alias historyRowDivider: root.divider
    property alias historyRowFocus: root.focusRing
    // downloadRow
    property alias downloadRowBackground: root.surface
    property alias downloadRowHover: root.surfaceHover
    property alias downloadRowPressed: root.surfacePressed
    property alias downloadRowSelected: root.surfaceSelected
    property alias downloadRowDisabled: root.surfaceDisabled
    property alias downloadRowTitle: root.textPrimary
    property alias downloadRowSubtitle: root.textSecondary
    property alias downloadRowMutedText: root.textMuted
    property alias downloadRowDisabledText: root.textDisabled
    property alias downloadRowIcon: root.iconSecondary
    property alias downloadRowActiveIcon: root.iconActive
    property alias downloadRowBorder: root.borderSubtle
    property alias downloadRowDivider: root.divider
    property alias downloadRowFocus: root.focusRing
    // deviceRow
    property alias deviceRowBackground: root.surface
    property alias deviceRowHover: root.surfaceHover
    property alias deviceRowPressed: root.surfacePressed
    property alias deviceRowSelected: root.surfaceSelected
    property alias deviceRowDisabled: root.surfaceDisabled
    property alias deviceRowTitle: root.textPrimary
    property alias deviceRowSubtitle: root.textSecondary
    property alias deviceRowMutedText: root.textMuted
    property alias deviceRowDisabledText: root.textDisabled
    property alias deviceRowIcon: root.iconSecondary
    property alias deviceRowActiveIcon: root.iconActive
    property alias deviceRowBorder: root.borderSubtle
    property alias deviceRowDivider: root.divider
    property alias deviceRowFocus: root.focusRing
    // settingsRow
    property alias settingsRowBackground: root.surface
    property alias settingsRowHover: root.surfaceHover
    property alias settingsRowPressed: root.surfacePressed
    property alias settingsRowSelected: root.surfaceSelected
    property alias settingsRowDisabled: root.surfaceDisabled
    property alias settingsRowTitle: root.textPrimary
    property alias settingsRowSubtitle: root.textSecondary
    property alias settingsRowMutedText: root.textMuted
    property alias settingsRowDisabledText: root.textDisabled
    property alias settingsRowIcon: root.iconSecondary
    property alias settingsRowActiveIcon: root.iconActive
    property alias settingsRowBorder: root.borderSubtle
    property alias settingsRowDivider: root.divider
    property alias settingsRowFocus: root.focusRing
    // menuItem
    property alias menuItemBackground: root.surface
    property alias menuItemHover: root.surfaceHover
    property alias menuItemPressed: root.surfacePressed
    property alias menuItemSelected: root.surfaceSelected
    property alias menuItemDisabled: root.surfaceDisabled
    property alias menuItemTitle: root.textPrimary
    property alias menuItemSubtitle: root.textSecondary
    property alias menuItemMutedText: root.textMuted
    property alias menuItemDisabledText: root.textDisabled
    property alias menuItemIcon: root.iconSecondary
    property alias menuItemActiveIcon: root.iconActive
    property alias menuItemBorder: root.borderSubtle
    property alias menuItemDivider: root.divider
    property alias menuItemFocus: root.focusRing
    // contextMenuItem
    property alias contextMenuItemBackground: root.surface
    property alias contextMenuItemHover: root.surfaceHover
    property alias contextMenuItemPressed: root.surfacePressed
    property alias contextMenuItemSelected: root.surfaceSelected
    property alias contextMenuItemDisabled: root.surfaceDisabled
    property alias contextMenuItemTitle: root.textPrimary
    property alias contextMenuItemSubtitle: root.textSecondary
    property alias contextMenuItemMutedText: root.textMuted
    property alias contextMenuItemDisabledText: root.textDisabled
    property alias contextMenuItemIcon: root.iconSecondary
    property alias contextMenuItemActiveIcon: root.iconActive
    property alias contextMenuItemBorder: root.borderSubtle
    property alias contextMenuItemDivider: root.divider
    property alias contextMenuItemFocus: root.focusRing
    // recentRow
    property alias recentRowBackground: root.surface
    property alias recentRowHover: root.surfaceHover
    property alias recentRowPressed: root.surfacePressed
    property alias recentRowSelected: root.surfaceSelected
    property alias recentRowDisabled: root.surfaceDisabled
    property alias recentRowTitle: root.textPrimary
    property alias recentRowSubtitle: root.textSecondary
    property alias recentRowMutedText: root.textMuted
    property alias recentRowDisabledText: root.textDisabled
    property alias recentRowIcon: root.iconSecondary
    property alias recentRowActiveIcon: root.iconActive
    property alias recentRowBorder: root.borderSubtle
    property alias recentRowDivider: root.divider
    property alias recentRowFocus: root.focusRing
    // favoriteRow
    property alias favoriteRowBackground: root.surface
    property alias favoriteRowHover: root.surfaceHover
    property alias favoriteRowPressed: root.surfacePressed
    property alias favoriteRowSelected: root.surfaceSelected
    property alias favoriteRowDisabled: root.surfaceDisabled
    property alias favoriteRowTitle: root.textPrimary
    property alias favoriteRowSubtitle: root.textSecondary
    property alias favoriteRowMutedText: root.textMuted
    property alias favoriteRowDisabledText: root.textDisabled
    property alias favoriteRowIcon: root.iconSecondary
    property alias favoriteRowActiveIcon: root.iconActive
    property alias favoriteRowBorder: root.borderSubtle
    property alias favoriteRowDivider: root.divider
    property alias favoriteRowFocus: root.focusRing
    // podcastRow
    property alias podcastRowBackground: root.surface
    property alias podcastRowHover: root.surfaceHover
    property alias podcastRowPressed: root.surfacePressed
    property alias podcastRowSelected: root.surfaceSelected
    property alias podcastRowDisabled: root.surfaceDisabled
    property alias podcastRowTitle: root.textPrimary
    property alias podcastRowSubtitle: root.textSecondary
    property alias podcastRowMutedText: root.textMuted
    property alias podcastRowDisabledText: root.textDisabled
    property alias podcastRowIcon: root.iconSecondary
    property alias podcastRowActiveIcon: root.iconActive
    property alias podcastRowBorder: root.borderSubtle
    property alias podcastRowDivider: root.divider
    property alias podcastRowFocus: root.focusRing
    // radioRow
    property alias radioRowBackground: root.surface
    property alias radioRowHover: root.surfaceHover
    property alias radioRowPressed: root.surfacePressed
    property alias radioRowSelected: root.surfaceSelected
    property alias radioRowDisabled: root.surfaceDisabled
    property alias radioRowTitle: root.textPrimary
    property alias radioRowSubtitle: root.textSecondary
    property alias radioRowMutedText: root.textMuted
    property alias radioRowDisabledText: root.textDisabled
    property alias radioRowIcon: root.iconSecondary
    property alias radioRowActiveIcon: root.iconActive
    property alias radioRowBorder: root.borderSubtle
    property alias radioRowDivider: root.divider
    property alias radioRowFocus: root.focusRing
    // chapterRow
    property alias chapterRowBackground: root.surface
    property alias chapterRowHover: root.surfaceHover
    property alias chapterRowPressed: root.surfacePressed
    property alias chapterRowSelected: root.surfaceSelected
    property alias chapterRowDisabled: root.surfaceDisabled
    property alias chapterRowTitle: root.textPrimary
    property alias chapterRowSubtitle: root.textSecondary
    property alias chapterRowMutedText: root.textMuted
    property alias chapterRowDisabledText: root.textDisabled
    property alias chapterRowIcon: root.iconSecondary
    property alias chapterRowActiveIcon: root.iconActive
    property alias chapterRowBorder: root.borderSubtle
    property alias chapterRowDivider: root.divider
    property alias chapterRowFocus: root.focusRing

    // ---- Button component aliases ----
    // primaryButton
    property alias primaryButtonBackground: root.primary
    property alias primaryButtonHover: root.primaryHover
    property alias primaryButtonPressed: root.primaryPressed
    property alias primaryButtonDisabled: root.surfaceDisabled
    property alias primaryButtonText: root.textOnPrimary
    property alias primaryButtonDisabledText: root.textDisabled
    property alias primaryButtonIcon: root.iconOnPrimary
    property alias primaryButtonDisabledIcon: root.iconDisabled
    property alias primaryButtonBorder: root.primaryBorder
    property alias primaryButtonFocus: root.focusRing
    // secondaryButton
    property alias secondaryButtonBackground: root.secondary
    property alias secondaryButtonHover: root.secondaryHover
    property alias secondaryButtonPressed: root.secondaryPressed
    property alias secondaryButtonDisabled: root.surfaceDisabled
    property alias secondaryButtonText: root.textOnSecondary
    property alias secondaryButtonDisabledText: root.textDisabled
    property alias secondaryButtonIcon: root.textOnSecondary
    property alias secondaryButtonDisabledIcon: root.iconDisabled
    property alias secondaryButtonBorder: root.secondary
    property alias secondaryButtonFocus: root.focusRing
    // dangerButton
    property alias dangerButtonBackground: root.danger
    property alias dangerButtonHover: root.dangerHover
    property alias dangerButtonPressed: root.dangerHover
    property alias dangerButtonDisabled: root.surfaceDisabled
    property alias dangerButtonText: root.textOnPrimary
    property alias dangerButtonDisabledText: root.textDisabled
    property alias dangerButtonIcon: root.textOnPrimary
    property alias dangerButtonDisabledIcon: root.iconDisabled
    property alias dangerButtonBorder: root.dangerBorder
    property alias dangerButtonFocus: root.focusRing
    // outlineButton
    property alias outlineButtonBackground: root.transparent
    property alias outlineButtonHover: root.surfaceHover
    property alias outlineButtonPressed: root.surfacePressed
    property alias outlineButtonDisabled: root.surfaceDisabled
    property alias outlineButtonText: root.textPrimary
    property alias outlineButtonDisabledText: root.textDisabled
    property alias outlineButtonIcon: root.iconPrimary
    property alias outlineButtonDisabledIcon: root.iconDisabled
    property alias outlineButtonBorder: root.borderStrong
    property alias outlineButtonFocus: root.focusRing
    // ghostButton
    property alias ghostButtonBackground: root.transparent
    property alias ghostButtonHover: root.surfaceHover
    property alias ghostButtonPressed: root.surfacePressed
    property alias ghostButtonDisabled: root.surfaceDisabled
    property alias ghostButtonText: root.textPrimary
    property alias ghostButtonDisabledText: root.textDisabled
    property alias ghostButtonIcon: root.iconPrimary
    property alias ghostButtonDisabledIcon: root.iconDisabled
    property alias ghostButtonBorder: root.transparent
    property alias ghostButtonFocus: root.focusRing

    // ---- Iconbutton component aliases ----
    // iconButton
    property alias iconButtonBackground: root.transparent
    property alias iconButtonHover: root.surfaceHover
    property alias iconButtonPressed: root.surfacePressed
    property alias iconButtonSelected: root.surfaceSelected
    property alias iconButtonDisabled: root.transparent
    property alias iconButtonIcon: root.iconPrimary
    property alias iconButtonActiveIcon: root.iconActive
    property alias iconButtonDisabledIcon: root.iconDisabled
    property alias iconButtonFocus: root.focusRing
    // playButton
    property alias playButtonBackground: root.primary
    property alias playButtonHover: root.primaryHover
    property alias playButtonPressed: root.primaryPressed
    property alias playButtonSelected: root.surfaceSelected
    property alias playButtonDisabled: root.transparent
    property alias playButtonIcon: root.iconOnPrimary
    property alias playButtonActiveIcon: root.iconOnPrimary
    property alias playButtonDisabledIcon: root.iconDisabled
    property alias playButtonFocus: root.focusRing
    // pauseButton
    property alias pauseButtonBackground: root.primary
    property alias pauseButtonHover: root.primaryHover
    property alias pauseButtonPressed: root.primaryPressed
    property alias pauseButtonSelected: root.surfaceSelected
    property alias pauseButtonDisabled: root.transparent
    property alias pauseButtonIcon: root.iconOnPrimary
    property alias pauseButtonActiveIcon: root.iconOnPrimary
    property alias pauseButtonDisabledIcon: root.iconDisabled
    property alias pauseButtonFocus: root.focusRing
    // nextButton
    property alias nextButtonBackground: root.transparent
    property alias nextButtonHover: root.surfaceHover
    property alias nextButtonPressed: root.surfacePressed
    property alias nextButtonSelected: root.surfaceSelected
    property alias nextButtonDisabled: root.transparent
    property alias nextButtonIcon: root.iconPrimary
    property alias nextButtonActiveIcon: root.iconActive
    property alias nextButtonDisabledIcon: root.iconDisabled
    property alias nextButtonFocus: root.focusRing
    // previousButton
    property alias previousButtonBackground: root.transparent
    property alias previousButtonHover: root.surfaceHover
    property alias previousButtonPressed: root.surfacePressed
    property alias previousButtonSelected: root.surfaceSelected
    property alias previousButtonDisabled: root.transparent
    property alias previousButtonIcon: root.iconPrimary
    property alias previousButtonActiveIcon: root.iconActive
    property alias previousButtonDisabledIcon: root.iconDisabled
    property alias previousButtonFocus: root.focusRing
    // skipForwardButton
    property alias skipForwardButtonBackground: root.transparent
    property alias skipForwardButtonHover: root.surfaceHover
    property alias skipForwardButtonPressed: root.surfacePressed
    property alias skipForwardButtonSelected: root.surfaceSelected
    property alias skipForwardButtonDisabled: root.transparent
    property alias skipForwardButtonIcon: root.iconPrimary
    property alias skipForwardButtonActiveIcon: root.iconActive
    property alias skipForwardButtonDisabledIcon: root.iconDisabled
    property alias skipForwardButtonFocus: root.focusRing
    // skipBackwardButton
    property alias skipBackwardButtonBackground: root.transparent
    property alias skipBackwardButtonHover: root.surfaceHover
    property alias skipBackwardButtonPressed: root.surfacePressed
    property alias skipBackwardButtonSelected: root.surfaceSelected
    property alias skipBackwardButtonDisabled: root.transparent
    property alias skipBackwardButtonIcon: root.iconPrimary
    property alias skipBackwardButtonActiveIcon: root.iconActive
    property alias skipBackwardButtonDisabledIcon: root.iconDisabled
    property alias skipBackwardButtonFocus: root.focusRing
    // shuffleButton
    property alias shuffleButtonBackground: root.transparent
    property alias shuffleButtonHover: root.surfaceHover
    property alias shuffleButtonPressed: root.surfacePressed
    property alias shuffleButtonSelected: root.primarySoft
    property alias shuffleButtonDisabled: root.transparent
    property alias shuffleButtonIcon: root.iconPrimary
    property alias shuffleButtonActiveIcon: root.iconActive
    property alias shuffleButtonDisabledIcon: root.iconDisabled
    property alias shuffleButtonFocus: root.focusRing
    // repeatButton
    property alias repeatButtonBackground: root.transparent
    property alias repeatButtonHover: root.surfaceHover
    property alias repeatButtonPressed: root.surfacePressed
    property alias repeatButtonSelected: root.primarySoft
    property alias repeatButtonDisabled: root.transparent
    property alias repeatButtonIcon: root.iconPrimary
    property alias repeatButtonActiveIcon: root.iconActive
    property alias repeatButtonDisabledIcon: root.iconDisabled
    property alias repeatButtonFocus: root.focusRing
    // repeatOneButton
    property alias repeatOneButtonBackground: root.transparent
    property alias repeatOneButtonHover: root.surfaceHover
    property alias repeatOneButtonPressed: root.surfacePressed
    property alias repeatOneButtonSelected: root.primarySoft
    property alias repeatOneButtonDisabled: root.transparent
    property alias repeatOneButtonIcon: root.iconPrimary
    property alias repeatOneButtonActiveIcon: root.iconActive
    property alias repeatOneButtonDisabledIcon: root.iconDisabled
    property alias repeatOneButtonFocus: root.focusRing
    // favoriteButton
    property alias favoriteButtonBackground: root.transparent
    property alias favoriteButtonHover: root.surfaceHover
    property alias favoriteButtonPressed: root.surfacePressed
    property alias favoriteButtonSelected: root.favoriteSoft
    property alias favoriteButtonDisabled: root.transparent
    property alias favoriteButtonIcon: root.iconPrimary
    property alias favoriteButtonActiveIcon: root.favorite
    property alias favoriteButtonDisabledIcon: root.iconDisabled
    property alias favoriteButtonFocus: root.focusRing
    // queueButton
    property alias queueButtonBackground: root.transparent
    property alias queueButtonHover: root.surfaceHover
    property alias queueButtonPressed: root.surfacePressed
    property alias queueButtonSelected: root.surfaceSelected
    property alias queueButtonDisabled: root.transparent
    property alias queueButtonIcon: root.iconPrimary
    property alias queueButtonActiveIcon: root.iconActive
    property alias queueButtonDisabledIcon: root.iconDisabled
    property alias queueButtonFocus: root.focusRing
    // lyricsButton
    property alias lyricsButtonBackground: root.transparent
    property alias lyricsButtonHover: root.surfaceHover
    property alias lyricsButtonPressed: root.surfacePressed
    property alias lyricsButtonSelected: root.surfaceSelected
    property alias lyricsButtonDisabled: root.transparent
    property alias lyricsButtonIcon: root.iconPrimary
    property alias lyricsButtonActiveIcon: root.iconActive
    property alias lyricsButtonDisabledIcon: root.iconDisabled
    property alias lyricsButtonFocus: root.focusRing
    // volumeButton
    property alias volumeButtonBackground: root.transparent
    property alias volumeButtonHover: root.surfaceHover
    property alias volumeButtonPressed: root.surfacePressed
    property alias volumeButtonSelected: root.surfaceSelected
    property alias volumeButtonDisabled: root.transparent
    property alias volumeButtonIcon: root.iconPrimary
    property alias volumeButtonActiveIcon: root.iconActive
    property alias volumeButtonDisabledIcon: root.iconDisabled
    property alias volumeButtonFocus: root.focusRing
    // muteButton
    property alias muteButtonBackground: root.transparent
    property alias muteButtonHover: root.surfaceHover
    property alias muteButtonPressed: root.surfacePressed
    property alias muteButtonSelected: root.surfaceSelected
    property alias muteButtonDisabled: root.transparent
    property alias muteButtonIcon: root.iconPrimary
    property alias muteButtonActiveIcon: root.iconActive
    property alias muteButtonDisabledIcon: root.iconDisabled
    property alias muteButtonFocus: root.focusRing
    // searchButton
    property alias searchButtonBackground: root.transparent
    property alias searchButtonHover: root.surfaceHover
    property alias searchButtonPressed: root.surfacePressed
    property alias searchButtonSelected: root.surfaceSelected
    property alias searchButtonDisabled: root.transparent
    property alias searchButtonIcon: root.iconPrimary
    property alias searchButtonActiveIcon: root.iconActive
    property alias searchButtonDisabledIcon: root.iconDisabled
    property alias searchButtonFocus: root.focusRing
    // backButton
    property alias backButtonBackground: root.transparent
    property alias backButtonHover: root.surfaceHover
    property alias backButtonPressed: root.surfacePressed
    property alias backButtonSelected: root.surfaceSelected
    property alias backButtonDisabled: root.transparent
    property alias backButtonIcon: root.iconPrimary
    property alias backButtonActiveIcon: root.iconActive
    property alias backButtonDisabledIcon: root.iconDisabled
    property alias backButtonFocus: root.focusRing
    // forwardButton
    property alias forwardButtonBackground: root.transparent
    property alias forwardButtonHover: root.surfaceHover
    property alias forwardButtonPressed: root.surfacePressed
    property alias forwardButtonSelected: root.surfaceSelected
    property alias forwardButtonDisabled: root.transparent
    property alias forwardButtonIcon: root.iconPrimary
    property alias forwardButtonActiveIcon: root.iconActive
    property alias forwardButtonDisabledIcon: root.iconDisabled
    property alias forwardButtonFocus: root.focusRing
    // moreButton
    property alias moreButtonBackground: root.transparent
    property alias moreButtonHover: root.surfaceHover
    property alias moreButtonPressed: root.surfacePressed
    property alias moreButtonSelected: root.surfaceSelected
    property alias moreButtonDisabled: root.transparent
    property alias moreButtonIcon: root.iconPrimary
    property alias moreButtonActiveIcon: root.iconActive
    property alias moreButtonDisabledIcon: root.iconDisabled
    property alias moreButtonFocus: root.focusRing
    // downloadButton
    property alias downloadButtonBackground: root.transparent
    property alias downloadButtonHover: root.surfaceHover
    property alias downloadButtonPressed: root.surfacePressed
    property alias downloadButtonSelected: root.surfaceSelected
    property alias downloadButtonDisabled: root.transparent
    property alias downloadButtonIcon: root.iconPrimary
    property alias downloadButtonActiveIcon: root.iconActive
    property alias downloadButtonDisabledIcon: root.iconDisabled
    property alias downloadButtonFocus: root.focusRing
    // addButton
    property alias addButtonBackground: root.transparent
    property alias addButtonHover: root.surfaceHover
    property alias addButtonPressed: root.surfacePressed
    property alias addButtonSelected: root.surfaceSelected
    property alias addButtonDisabled: root.transparent
    property alias addButtonIcon: root.iconPrimary
    property alias addButtonActiveIcon: root.iconActive
    property alias addButtonDisabledIcon: root.iconDisabled
    property alias addButtonFocus: root.focusRing
    // removeButton
    property alias removeButtonBackground: root.transparent
    property alias removeButtonHover: root.dangerSoft
    property alias removeButtonPressed: root.surfacePressed
    property alias removeButtonSelected: root.surfaceSelected
    property alias removeButtonDisabled: root.transparent
    property alias removeButtonIcon: root.iconPrimary
    property alias removeButtonActiveIcon: root.danger
    property alias removeButtonDisabledIcon: root.iconDisabled
    property alias removeButtonFocus: root.focusRing
    // closeButton
    property alias closeButtonBackground: root.transparent
    property alias closeButtonHover: root.dangerSoft
    property alias closeButtonPressed: root.dangerSoft
    property alias closeButtonSelected: root.surfaceSelected
    property alias closeButtonDisabled: root.transparent
    property alias closeButtonIcon: root.iconPrimary
    property alias closeButtonActiveIcon: root.danger
    property alias closeButtonDisabledIcon: root.iconDisabled
    property alias closeButtonFocus: root.focusRing
    // maximizeButton
    property alias maximizeButtonBackground: root.transparent
    property alias maximizeButtonHover: root.surfaceHover
    property alias maximizeButtonPressed: root.surfacePressed
    property alias maximizeButtonSelected: root.surfaceSelected
    property alias maximizeButtonDisabled: root.transparent
    property alias maximizeButtonIcon: root.iconPrimary
    property alias maximizeButtonActiveIcon: root.iconActive
    property alias maximizeButtonDisabledIcon: root.iconDisabled
    property alias maximizeButtonFocus: root.focusRing
    // minimizeButton
    property alias minimizeButtonBackground: root.transparent
    property alias minimizeButtonHover: root.surfaceHover
    property alias minimizeButtonPressed: root.surfacePressed
    property alias minimizeButtonSelected: root.surfaceSelected
    property alias minimizeButtonDisabled: root.transparent
    property alias minimizeButtonIcon: root.iconPrimary
    property alias minimizeButtonActiveIcon: root.iconActive
    property alias minimizeButtonDisabledIcon: root.iconDisabled
    property alias minimizeButtonFocus: root.focusRing
    // fullscreenButton
    property alias fullscreenButtonBackground: root.transparent
    property alias fullscreenButtonHover: root.surfaceHover
    property alias fullscreenButtonPressed: root.surfacePressed
    property alias fullscreenButtonSelected: root.surfaceSelected
    property alias fullscreenButtonDisabled: root.transparent
    property alias fullscreenButtonIcon: root.iconPrimary
    property alias fullscreenButtonActiveIcon: root.iconActive
    property alias fullscreenButtonDisabledIcon: root.iconDisabled
    property alias fullscreenButtonFocus: root.focusRing
    // castButton
    property alias castButtonBackground: root.transparent
    property alias castButtonHover: root.surfaceHover
    property alias castButtonPressed: root.surfacePressed
    property alias castButtonSelected: root.surfaceSelected
    property alias castButtonDisabled: root.transparent
    property alias castButtonIcon: root.iconPrimary
    property alias castButtonActiveIcon: root.iconActive
    property alias castButtonDisabledIcon: root.iconDisabled
    property alias castButtonFocus: root.focusRing
    // equalizerButton
    property alias equalizerButtonBackground: root.transparent
    property alias equalizerButtonHover: root.surfaceHover
    property alias equalizerButtonPressed: root.surfacePressed
    property alias equalizerButtonSelected: root.surfaceSelected
    property alias equalizerButtonDisabled: root.transparent
    property alias equalizerButtonIcon: root.iconPrimary
    property alias equalizerButtonActiveIcon: root.iconActive
    property alias equalizerButtonDisabledIcon: root.iconDisabled
    property alias equalizerButtonFocus: root.focusRing
    // sleepTimerButton
    property alias sleepTimerButtonBackground: root.transparent
    property alias sleepTimerButtonHover: root.surfaceHover
    property alias sleepTimerButtonPressed: root.surfacePressed
    property alias sleepTimerButtonSelected: root.surfaceSelected
    property alias sleepTimerButtonDisabled: root.transparent
    property alias sleepTimerButtonIcon: root.iconPrimary
    property alias sleepTimerButtonActiveIcon: root.iconActive
    property alias sleepTimerButtonDisabledIcon: root.iconDisabled
    property alias sleepTimerButtonFocus: root.focusRing
    // playlistButton
    property alias playlistButtonBackground: root.transparent
    property alias playlistButtonHover: root.surfaceHover
    property alias playlistButtonPressed: root.surfacePressed
    property alias playlistButtonSelected: root.surfaceSelected
    property alias playlistButtonDisabled: root.transparent
    property alias playlistButtonIcon: root.iconPrimary
    property alias playlistButtonActiveIcon: root.iconActive
    property alias playlistButtonDisabledIcon: root.iconDisabled
    property alias playlistButtonFocus: root.focusRing
    // settingsButton
    property alias settingsButtonBackground: root.transparent
    property alias settingsButtonHover: root.surfaceHover
    property alias settingsButtonPressed: root.surfacePressed
    property alias settingsButtonSelected: root.surfaceSelected
    property alias settingsButtonDisabled: root.transparent
    property alias settingsButtonIcon: root.iconPrimary
    property alias settingsButtonActiveIcon: root.iconActive
    property alias settingsButtonDisabledIcon: root.iconDisabled
    property alias settingsButtonFocus: root.focusRing

    // ---- Input component aliases ----
    // input
    property alias inputBackground: root.surface
    property alias inputHover: root.surfaceHover
    property alias inputText: root.textPrimary
    property alias inputPlaceholder: root.textPlaceholder
    property alias inputDisabled: root.surfaceDisabled
    property alias inputDisabledText: root.textDisabled
    property alias inputBorder: root.border
    property alias inputHoverBorder: root.borderStrong
    property alias inputFocusBorder: root.focusRing
    property alias inputErrorBorder: root.dangerBorder
    property alias inputIcon: root.iconSecondary
    property alias inputSelection: root.selectionBackground
    property alias inputSelectedText: root.selectionText
    // textField
    property alias textFieldBackground: root.surface
    property alias textFieldHover: root.surfaceHover
    property alias textFieldText: root.textPrimary
    property alias textFieldPlaceholder: root.textPlaceholder
    property alias textFieldDisabled: root.surfaceDisabled
    property alias textFieldDisabledText: root.textDisabled
    property alias textFieldBorder: root.border
    property alias textFieldHoverBorder: root.borderStrong
    property alias textFieldFocusBorder: root.focusRing
    property alias textFieldErrorBorder: root.dangerBorder
    property alias textFieldIcon: root.iconSecondary
    property alias textFieldSelection: root.selectionBackground
    property alias textFieldSelectedText: root.selectionText
    // searchField
    property alias searchFieldBackground: root.surface
    property alias searchFieldHover: root.surfaceHover
    property alias searchFieldText: root.textPrimary
    property alias searchFieldPlaceholder: root.textPlaceholder
    property alias searchFieldDisabled: root.surfaceDisabled
    property alias searchFieldDisabledText: root.textDisabled
    property alias searchFieldBorder: root.border
    property alias searchFieldHoverBorder: root.borderStrong
    property alias searchFieldFocusBorder: root.focusRing
    property alias searchFieldErrorBorder: root.dangerBorder
    property alias searchFieldIcon: root.iconSecondary
    property alias searchFieldSelection: root.selectionBackground
    property alias searchFieldSelectedText: root.selectionText
    // filterField
    property alias filterFieldBackground: root.surface
    property alias filterFieldHover: root.surfaceHover
    property alias filterFieldText: root.textPrimary
    property alias filterFieldPlaceholder: root.textPlaceholder
    property alias filterFieldDisabled: root.surfaceDisabled
    property alias filterFieldDisabledText: root.textDisabled
    property alias filterFieldBorder: root.border
    property alias filterFieldHoverBorder: root.borderStrong
    property alias filterFieldFocusBorder: root.focusRing
    property alias filterFieldErrorBorder: root.dangerBorder
    property alias filterFieldIcon: root.iconSecondary
    property alias filterFieldSelection: root.selectionBackground
    property alias filterFieldSelectedText: root.selectionText
    // playlistNameField
    property alias playlistNameFieldBackground: root.surface
    property alias playlistNameFieldHover: root.surfaceHover
    property alias playlistNameFieldText: root.textPrimary
    property alias playlistNameFieldPlaceholder: root.textPlaceholder
    property alias playlistNameFieldDisabled: root.surfaceDisabled
    property alias playlistNameFieldDisabledText: root.textDisabled
    property alias playlistNameFieldBorder: root.border
    property alias playlistNameFieldHoverBorder: root.borderStrong
    property alias playlistNameFieldFocusBorder: root.focusRing
    property alias playlistNameFieldErrorBorder: root.dangerBorder
    property alias playlistNameFieldIcon: root.iconSecondary
    property alias playlistNameFieldSelection: root.selectionBackground
    property alias playlistNameFieldSelectedText: root.selectionText
    // metadataField
    property alias metadataFieldBackground: root.surface
    property alias metadataFieldHover: root.surfaceHover
    property alias metadataFieldText: root.textPrimary
    property alias metadataFieldPlaceholder: root.textPlaceholder
    property alias metadataFieldDisabled: root.surfaceDisabled
    property alias metadataFieldDisabledText: root.textDisabled
    property alias metadataFieldBorder: root.border
    property alias metadataFieldHoverBorder: root.borderStrong
    property alias metadataFieldFocusBorder: root.focusRing
    property alias metadataFieldErrorBorder: root.dangerBorder
    property alias metadataFieldIcon: root.iconSecondary
    property alias metadataFieldSelection: root.selectionBackground
    property alias metadataFieldSelectedText: root.selectionText
    // urlField
    property alias urlFieldBackground: root.surface
    property alias urlFieldHover: root.surfaceHover
    property alias urlFieldText: root.textPrimary
    property alias urlFieldPlaceholder: root.textPlaceholder
    property alias urlFieldDisabled: root.surfaceDisabled
    property alias urlFieldDisabledText: root.textDisabled
    property alias urlFieldBorder: root.border
    property alias urlFieldHoverBorder: root.borderStrong
    property alias urlFieldFocusBorder: root.focusRing
    property alias urlFieldErrorBorder: root.dangerBorder
    property alias urlFieldIcon: root.iconSecondary
    property alias urlFieldSelection: root.selectionBackground
    property alias urlFieldSelectedText: root.selectionText
    // comboBox
    property alias comboBoxBackground: root.surface
    property alias comboBoxHover: root.surfaceHover
    property alias comboBoxText: root.textPrimary
    property alias comboBoxPlaceholder: root.textPlaceholder
    property alias comboBoxDisabled: root.surfaceDisabled
    property alias comboBoxDisabledText: root.textDisabled
    property alias comboBoxBorder: root.border
    property alias comboBoxHoverBorder: root.borderStrong
    property alias comboBoxFocusBorder: root.focusRing
    property alias comboBoxErrorBorder: root.dangerBorder
    property alias comboBoxIcon: root.iconSecondary
    property alias comboBoxSelection: root.selectionBackground
    property alias comboBoxSelectedText: root.selectionText
    // spinBox
    property alias spinBoxBackground: root.surface
    property alias spinBoxHover: root.surfaceHover
    property alias spinBoxText: root.textPrimary
    property alias spinBoxPlaceholder: root.textPlaceholder
    property alias spinBoxDisabled: root.surfaceDisabled
    property alias spinBoxDisabledText: root.textDisabled
    property alias spinBoxBorder: root.border
    property alias spinBoxHoverBorder: root.borderStrong
    property alias spinBoxFocusBorder: root.focusRing
    property alias spinBoxErrorBorder: root.dangerBorder
    property alias spinBoxIcon: root.iconSecondary
    property alias spinBoxSelection: root.selectionBackground
    property alias spinBoxSelectedText: root.selectionText

    // ---- Badge component aliases ----
    // badge
    property alias badgeBackground: root.neutralBadgeBackground
    property alias badgeText: root.neutralBadgeText
    property alias badgeIcon: root.iconSecondary
    property alias badgeBorder: root.borderSubtle
    // chip
    property alias chipBackground: root.neutralBadgeBackground
    property alias chipText: root.neutralBadgeText
    property alias chipIcon: root.iconSecondary
    property alias chipBorder: root.borderSubtle
    // explicitBadge
    property alias explicitBadgeBackground: root.neutralBadgeBackground
    property alias explicitBadgeText: root.explicitContent
    property alias explicitBadgeIcon: root.explicitContent
    property alias explicitBadgeBorder: root.borderSubtle
    // losslessBadge
    property alias losslessBadgeBackground: root.successSoft
    property alias losslessBadgeText: root.qualityLossless
    property alias losslessBadgeIcon: root.qualityLossless
    property alias losslessBadgeBorder: root.successBorder
    // qualityBadge
    property alias qualityBadgeBackground: root.neutralBadgeBackground
    property alias qualityBadgeText: root.qualityHigh
    property alias qualityBadgeIcon: root.qualityHigh
    property alias qualityBadgeBorder: root.borderSubtle
    // offlineBadge
    property alias offlineBadgeBackground: root.neutralBadgeBackground
    property alias offlineBadgeText: root.offlineIndicator
    property alias offlineBadgeIcon: root.offlineIndicator
    property alias offlineBadgeBorder: root.borderSubtle
    // liveBadge
    property alias liveBadgeBackground: root.dangerSoft
    property alias liveBadgeText: root.liveIndicator
    property alias liveBadgeIcon: root.liveIndicator
    property alias liveBadgeBorder: root.dangerBorder
    // downloadBadge
    property alias downloadBadgeBackground: root.successSoft
    property alias downloadBadgeText: root.success
    property alias downloadBadgeIcon: root.success
    property alias downloadBadgeBorder: root.borderSubtle
    // countBadge
    property alias countBadgeBackground: root.neutralBadgeBackground
    property alias countBadgeText: root.neutralBadgeText
    property alias countBadgeIcon: root.iconSecondary
    property alias countBadgeBorder: root.borderSubtle
    // genreChip
    property alias genreChipBackground: root.neutralBadgeBackground
    property alias genreChipText: root.neutralBadgeText
    property alias genreChipIcon: root.iconSecondary
    property alias genreChipBorder: root.borderSubtle
    // filterChip
    property alias filterChipBackground: root.primarySoft
    property alias filterChipText: root.textLink
    property alias filterChipIcon: root.iconActive
    property alias filterChipBorder: root.borderSubtle

    // ---- Slider component aliases ----
    // slider
    property alias sliderTrack: root.progressTrack
    property alias sliderFill: root.progressFill
    property alias sliderBuffer: root.progressBuffer
    property alias sliderDisabledTrack: root.surfaceDisabled
    property alias sliderDisabledFill: root.iconDisabled
    property alias sliderFocus: root.focusRing
    property alias sliderLabel: root.textSecondary
    property alias sliderValue: root.textPrimary
    // seekBar
    property alias seekBarTrack: root.progressTrack
    property alias seekBarFill: root.progressFill
    property alias seekBarBuffer: root.progressBuffer
    property alias seekBarHandle: root.sliderHandle
    property alias seekBarHandleHover: root.sliderHandleHover
    property alias seekBarDisabledTrack: root.surfaceDisabled
    property alias seekBarDisabledFill: root.iconDisabled
    property alias seekBarFocus: root.focusRing
    property alias seekBarLabel: root.textSecondary
    property alias seekBarValue: root.textPrimary
    // volumeSlider
    property alias volumeSliderTrack: root.progressTrack
    property alias volumeSliderFill: root.progressFill
    property alias volumeSliderBuffer: root.progressBuffer
    property alias volumeSliderHandle: root.sliderHandle
    property alias volumeSliderHandleHover: root.sliderHandleHover
    property alias volumeSliderDisabledTrack: root.surfaceDisabled
    property alias volumeSliderDisabledFill: root.iconDisabled
    property alias volumeSliderFocus: root.focusRing
    property alias volumeSliderLabel: root.textSecondary
    property alias volumeSliderValue: root.textPrimary
    // balanceSlider
    property alias balanceSliderTrack: root.progressTrack
    property alias balanceSliderFill: root.progressFill
    property alias balanceSliderBuffer: root.progressBuffer
    property alias balanceSliderHandle: root.sliderHandle
    property alias balanceSliderHandleHover: root.sliderHandleHover
    property alias balanceSliderDisabledTrack: root.surfaceDisabled
    property alias balanceSliderDisabledFill: root.iconDisabled
    property alias balanceSliderFocus: root.focusRing
    property alias balanceSliderLabel: root.textSecondary
    property alias balanceSliderValue: root.textPrimary
    // speedSlider
    property alias speedSliderTrack: root.progressTrack
    property alias speedSliderFill: root.progressFill
    property alias speedSliderBuffer: root.progressBuffer
    property alias speedSliderHandle: root.sliderHandle
    property alias speedSliderHandleHover: root.sliderHandleHover
    property alias speedSliderDisabledTrack: root.surfaceDisabled
    property alias speedSliderDisabledFill: root.iconDisabled
    property alias speedSliderFocus: root.focusRing
    property alias speedSliderLabel: root.textSecondary
    property alias speedSliderValue: root.textPrimary
    // crossfadeSlider
    property alias crossfadeSliderTrack: root.progressTrack
    property alias crossfadeSliderFill: root.progressFill
    property alias crossfadeSliderBuffer: root.progressBuffer
    property alias crossfadeSliderHandle: root.sliderHandle
    property alias crossfadeSliderHandleHover: root.sliderHandleHover
    property alias crossfadeSliderDisabledTrack: root.surfaceDisabled
    property alias crossfadeSliderDisabledFill: root.iconDisabled
    property alias crossfadeSliderFocus: root.focusRing
    property alias crossfadeSliderLabel: root.textSecondary
    property alias crossfadeSliderValue: root.textPrimary
    // equalizerSlider
    property alias equalizerSliderTrack: root.progressTrack
    property alias equalizerSliderFill: root.progressFill
    property alias equalizerSliderBuffer: root.progressBuffer
    property alias equalizerSliderHandle: root.sliderHandle
    property alias equalizerSliderHandleHover: root.sliderHandleHover
    property alias equalizerSliderDisabledTrack: root.surfaceDisabled
    property alias equalizerSliderDisabledFill: root.iconDisabled
    property alias equalizerSliderFocus: root.focusRing
    property alias equalizerSliderLabel: root.textSecondary
    property alias equalizerSliderValue: root.textPrimary
    // gainSlider
    property alias gainSliderTrack: root.progressTrack
    property alias gainSliderFill: root.progressFill
    property alias gainSliderBuffer: root.progressBuffer
    property alias gainSliderHandle: root.sliderHandle
    property alias gainSliderHandleHover: root.sliderHandleHover
    property alias gainSliderDisabledTrack: root.surfaceDisabled
    property alias gainSliderDisabledFill: root.iconDisabled
    property alias gainSliderFocus: root.focusRing
    property alias gainSliderLabel: root.textSecondary
    property alias gainSliderValue: root.textPrimary
    // sleepTimerSlider
    property alias sleepTimerSliderTrack: root.progressTrack
    property alias sleepTimerSliderFill: root.progressFill
    property alias sleepTimerSliderBuffer: root.progressBuffer
    property alias sleepTimerSliderHandle: root.sliderHandle
    property alias sleepTimerSliderHandleHover: root.sliderHandleHover
    property alias sleepTimerSliderDisabledTrack: root.surfaceDisabled
    property alias sleepTimerSliderDisabledFill: root.iconDisabled
    property alias sleepTimerSliderFocus: root.focusRing
    property alias sleepTimerSliderLabel: root.textSecondary
    property alias sleepTimerSliderValue: root.textPrimary
    // progressBar
    property alias progressBarTrack: root.progressTrack
    property alias progressBarFill: root.progressFill
    property alias progressBarBuffer: root.progressBuffer
    property alias progressBarHandle: root.sliderHandle
    property alias progressBarHandleHover: root.sliderHandleHover
    property alias progressBarDisabledTrack: root.surfaceDisabled
    property alias progressBarDisabledFill: root.iconDisabled
    property alias progressBarFocus: root.focusRing
    property alias progressBarLabel: root.textSecondary
    property alias progressBarValue: root.textPrimary
    // downloadProgress
    property alias downloadProgressTrack: root.progressTrack
    property alias downloadProgressFill: root.progressFill
    property alias downloadProgressBuffer: root.progressBuffer
    property alias downloadProgressHandle: root.sliderHandle
    property alias downloadProgressHandleHover: root.sliderHandleHover
    property alias downloadProgressDisabledTrack: root.surfaceDisabled
    property alias downloadProgressDisabledFill: root.iconDisabled
    property alias downloadProgressFocus: root.focusRing
    property alias downloadProgressLabel: root.textSecondary
    property alias downloadProgressValue: root.textPrimary
    // scanProgress
    property alias scanProgressTrack: root.progressTrack
    property alias scanProgressFill: root.progressFill
    property alias scanProgressBuffer: root.progressBuffer
    property alias scanProgressHandle: root.sliderHandle
    property alias scanProgressHandleHover: root.sliderHandleHover
    property alias scanProgressDisabledTrack: root.surfaceDisabled
    property alias scanProgressDisabledFill: root.iconDisabled
    property alias scanProgressFocus: root.focusRing
    property alias scanProgressLabel: root.textSecondary
    property alias scanProgressValue: root.textPrimary

    // ---- Card component aliases ----
    // card
    property alias cardBackground: root.surfaceRaised
    property alias cardHover: root.surfaceHover
    property alias cardPressed: root.surfacePressed
    property alias cardSelected: root.surfaceSelected
    property alias cardBorder: root.borderSubtle
    property alias cardTitle: root.textPrimary
    property alias cardSubtitle: root.textSecondary
    property alias cardMeta: root.textMuted
    property alias cardIcon: root.iconSecondary
    property alias cardPlaceholder: root.artworkPlaceholderStart
    property alias cardPlaceholderIcon: root.artworkPlaceholderIcon
    property alias cardOverlay: root.artworkOverlay
    property alias cardOverlayText: root.onArtworkPrimary
    property alias cardFocus: root.focusRing
    // albumCard
    property alias albumCardBackground: root.surfaceRaised
    property alias albumCardHover: root.surfaceHover
    property alias albumCardPressed: root.surfacePressed
    property alias albumCardSelected: root.surfaceSelected
    property alias albumCardBorder: root.borderSubtle
    property alias albumCardTitle: root.textPrimary
    property alias albumCardSubtitle: root.textSecondary
    property alias albumCardMeta: root.textMuted
    property alias albumCardIcon: root.iconSecondary
    property alias albumCardPlaceholder: root.artworkPlaceholderStart
    property alias albumCardPlaceholderIcon: root.artworkPlaceholderIcon
    property alias albumCardOverlay: root.artworkOverlay
    property alias albumCardOverlayText: root.onArtworkPrimary
    property alias albumCardFocus: root.focusRing
    // artistCard
    property alias artistCardBackground: root.surfaceRaised
    property alias artistCardHover: root.surfaceHover
    property alias artistCardPressed: root.surfacePressed
    property alias artistCardSelected: root.surfaceSelected
    property alias artistCardBorder: root.borderSubtle
    property alias artistCardTitle: root.textPrimary
    property alias artistCardSubtitle: root.textSecondary
    property alias artistCardMeta: root.textMuted
    property alias artistCardIcon: root.iconSecondary
    property alias artistCardPlaceholder: root.artworkPlaceholderStart
    property alias artistCardPlaceholderIcon: root.artworkPlaceholderIcon
    property alias artistCardOverlay: root.artworkOverlay
    property alias artistCardOverlayText: root.onArtworkPrimary
    property alias artistCardFocus: root.focusRing
    // playlistCard
    property alias playlistCardBackground: root.surfaceRaised
    property alias playlistCardHover: root.surfaceHover
    property alias playlistCardPressed: root.surfacePressed
    property alias playlistCardSelected: root.surfaceSelected
    property alias playlistCardBorder: root.borderSubtle
    property alias playlistCardTitle: root.textPrimary
    property alias playlistCardSubtitle: root.textSecondary
    property alias playlistCardMeta: root.textMuted
    property alias playlistCardIcon: root.iconSecondary
    property alias playlistCardPlaceholder: root.artworkPlaceholderStart
    property alias playlistCardPlaceholderIcon: root.artworkPlaceholderIcon
    property alias playlistCardOverlay: root.artworkOverlay
    property alias playlistCardOverlayText: root.onArtworkPrimary
    property alias playlistCardFocus: root.focusRing
    // genreCard
    property alias genreCardBackground: root.surfaceRaised
    property alias genreCardHover: root.surfaceHover
    property alias genreCardPressed: root.surfacePressed
    property alias genreCardSelected: root.surfaceSelected
    property alias genreCardBorder: root.borderSubtle
    property alias genreCardTitle: root.textPrimary
    property alias genreCardSubtitle: root.textSecondary
    property alias genreCardMeta: root.textMuted
    property alias genreCardIcon: root.iconSecondary
    property alias genreCardPlaceholder: root.artworkPlaceholderStart
    property alias genreCardPlaceholderIcon: root.artworkPlaceholderIcon
    property alias genreCardOverlay: root.artworkOverlay
    property alias genreCardOverlayText: root.onArtworkPrimary
    property alias genreCardFocus: root.focusRing
    // folderCard
    property alias folderCardBackground: root.surfaceRaised
    property alias folderCardHover: root.surfaceHover
    property alias folderCardPressed: root.surfacePressed
    property alias folderCardSelected: root.surfaceSelected
    property alias folderCardBorder: root.borderSubtle
    property alias folderCardTitle: root.textPrimary
    property alias folderCardSubtitle: root.textSecondary
    property alias folderCardMeta: root.textMuted
    property alias folderCardIcon: root.iconSecondary
    property alias folderCardPlaceholder: root.artworkPlaceholderStart
    property alias folderCardPlaceholderIcon: root.artworkPlaceholderIcon
    property alias folderCardOverlay: root.artworkOverlay
    property alias folderCardOverlayText: root.onArtworkPrimary
    property alias folderCardFocus: root.focusRing
    // trackCard
    property alias trackCardBackground: root.surfaceRaised
    property alias trackCardHover: root.surfaceHover
    property alias trackCardPressed: root.surfacePressed
    property alias trackCardSelected: root.surfaceSelected
    property alias trackCardBorder: root.borderSubtle
    property alias trackCardTitle: root.textPrimary
    property alias trackCardSubtitle: root.textSecondary
    property alias trackCardMeta: root.textMuted
    property alias trackCardIcon: root.iconSecondary
    property alias trackCardPlaceholder: root.artworkPlaceholderStart
    property alias trackCardPlaceholderIcon: root.artworkPlaceholderIcon
    property alias trackCardOverlay: root.artworkOverlay
    property alias trackCardOverlayText: root.onArtworkPrimary
    property alias trackCardFocus: root.focusRing
    // podcastCard
    property alias podcastCardBackground: root.surfaceRaised
    property alias podcastCardHover: root.surfaceHover
    property alias podcastCardPressed: root.surfacePressed
    property alias podcastCardSelected: root.surfaceSelected
    property alias podcastCardBorder: root.borderSubtle
    property alias podcastCardTitle: root.textPrimary
    property alias podcastCardSubtitle: root.textSecondary
    property alias podcastCardMeta: root.textMuted
    property alias podcastCardIcon: root.iconSecondary
    property alias podcastCardPlaceholder: root.artworkPlaceholderStart
    property alias podcastCardPlaceholderIcon: root.artworkPlaceholderIcon
    property alias podcastCardOverlay: root.artworkOverlay
    property alias podcastCardOverlayText: root.onArtworkPrimary
    property alias podcastCardFocus: root.focusRing
    // radioCard
    property alias radioCardBackground: root.surfaceRaised
    property alias radioCardHover: root.surfaceHover
    property alias radioCardPressed: root.surfacePressed
    property alias radioCardSelected: root.surfaceSelected
    property alias radioCardBorder: root.borderSubtle
    property alias radioCardTitle: root.textPrimary
    property alias radioCardSubtitle: root.textSecondary
    property alias radioCardMeta: root.textMuted
    property alias radioCardIcon: root.iconSecondary
    property alias radioCardPlaceholder: root.artworkPlaceholderStart
    property alias radioCardPlaceholderIcon: root.artworkPlaceholderIcon
    property alias radioCardOverlay: root.artworkOverlay
    property alias radioCardOverlayText: root.onArtworkPrimary
    property alias radioCardFocus: root.focusRing
    // recommendationCard
    property alias recommendationCardBackground: root.surfaceRaised
    property alias recommendationCardHover: root.surfaceHover
    property alias recommendationCardPressed: root.surfacePressed
    property alias recommendationCardSelected: root.surfaceSelected
    property alias recommendationCardBorder: root.borderSubtle
    property alias recommendationCardTitle: root.textPrimary
    property alias recommendationCardSubtitle: root.textSecondary
    property alias recommendationCardMeta: root.textMuted
    property alias recommendationCardIcon: root.iconSecondary
    property alias recommendationCardPlaceholder: root.artworkPlaceholderStart
    property alias recommendationCardPlaceholderIcon: root.artworkPlaceholderIcon
    property alias recommendationCardOverlay: root.artworkOverlay
    property alias recommendationCardOverlayText: root.onArtworkPrimary
    property alias recommendationCardFocus: root.focusRing
    // recentlyPlayedCard
    property alias recentlyPlayedCardBackground: root.surfaceRaised
    property alias recentlyPlayedCardHover: root.surfaceHover
    property alias recentlyPlayedCardPressed: root.surfacePressed
    property alias recentlyPlayedCardSelected: root.surfaceSelected
    property alias recentlyPlayedCardBorder: root.borderSubtle
    property alias recentlyPlayedCardTitle: root.textPrimary
    property alias recentlyPlayedCardSubtitle: root.textSecondary
    property alias recentlyPlayedCardMeta: root.textMuted
    property alias recentlyPlayedCardIcon: root.iconSecondary
    property alias recentlyPlayedCardPlaceholder: root.artworkPlaceholderStart
    property alias recentlyPlayedCardPlaceholderIcon: root.artworkPlaceholderIcon
    property alias recentlyPlayedCardOverlay: root.artworkOverlay
    property alias recentlyPlayedCardOverlayText: root.onArtworkPrimary
    property alias recentlyPlayedCardFocus: root.focusRing
    // favoriteCard
    property alias favoriteCardBackground: root.surfaceRaised
    property alias favoriteCardHover: root.surfaceHover
    property alias favoriteCardPressed: root.surfacePressed
    property alias favoriteCardSelected: root.surfaceSelected
    property alias favoriteCardBorder: root.borderSubtle
    property alias favoriteCardTitle: root.textPrimary
    property alias favoriteCardSubtitle: root.textSecondary
    property alias favoriteCardMeta: root.textMuted
    property alias favoriteCardIcon: root.iconSecondary
    property alias favoriteCardPlaceholder: root.artworkPlaceholderStart
    property alias favoriteCardPlaceholderIcon: root.artworkPlaceholderIcon
    property alias favoriteCardOverlay: root.artworkOverlay
    property alias favoriteCardOverlayText: root.onArtworkPrimary
    property alias favoriteCardFocus: root.focusRing

    // ---- Nav component aliases ----
    // navItem
    property alias navItemBackground: root.surface
    property alias navItemHover: root.surfaceHover
    property alias navItemPressed: root.surfacePressed
    property alias navItemSelected: root.surfaceSelected
    property alias navItemText: root.textSecondary
    property alias navItemActiveText: root.trackPlaying
    property alias navItemIcon: root.iconSecondary
    property alias navItemActiveIcon: root.iconActive
    property alias navItemIndicator: root.primary
    property alias navItemBorder: root.border
    property alias navItemFocus: root.focusRing
    // sidebarItem
    property alias sidebarItemBackground: root.surface
    property alias sidebarItemHover: root.surfaceHover
    property alias sidebarItemPressed: root.surfacePressed
    property alias sidebarItemSelected: root.surfaceSelected
    property alias sidebarItemText: root.textSecondary
    property alias sidebarItemActiveText: root.trackPlaying
    property alias sidebarItemIcon: root.iconSecondary
    property alias sidebarItemActiveIcon: root.iconActive
    property alias sidebarItemIndicator: root.primary
    property alias sidebarItemBorder: root.border
    property alias sidebarItemFocus: root.focusRing
    // bottomNavItem
    property alias bottomNavItemBackground: root.surface
    property alias bottomNavItemHover: root.surfaceHover
    property alias bottomNavItemPressed: root.surfacePressed
    property alias bottomNavItemSelected: root.surfaceSelected
    property alias bottomNavItemText: root.textSecondary
    property alias bottomNavItemActiveText: root.trackPlaying
    property alias bottomNavItemIcon: root.iconSecondary
    property alias bottomNavItemActiveIcon: root.iconActive
    property alias bottomNavItemIndicator: root.primary
    property alias bottomNavItemBorder: root.border
    property alias bottomNavItemFocus: root.focusRing
    // tabItem
    property alias tabItemBackground: root.surface
    property alias tabItemHover: root.surfaceHover
    property alias tabItemPressed: root.surfacePressed
    property alias tabItemSelected: root.surfaceSelected
    property alias tabItemText: root.textSecondary
    property alias tabItemActiveText: root.trackPlaying
    property alias tabItemIcon: root.iconSecondary
    property alias tabItemActiveIcon: root.iconActive
    property alias tabItemIndicator: root.primary
    property alias tabItemBorder: root.border
    property alias tabItemFocus: root.focusRing
    // navigationRailItem
    property alias navigationRailItemBackground: root.surface
    property alias navigationRailItemHover: root.surfaceHover
    property alias navigationRailItemPressed: root.surfacePressed
    property alias navigationRailItemSelected: root.surfaceSelected
    property alias navigationRailItemText: root.textSecondary
    property alias navigationRailItemActiveText: root.trackPlaying
    property alias navigationRailItemIcon: root.iconSecondary
    property alias navigationRailItemActiveIcon: root.iconActive
    property alias navigationRailItemIndicator: root.primary
    property alias navigationRailItemBorder: root.border
    property alias navigationRailItemFocus: root.focusRing
    // breadcrumbItem
    property alias breadcrumbItemBackground: root.surface
    property alias breadcrumbItemHover: root.surfaceHover
    property alias breadcrumbItemPressed: root.surfacePressed
    property alias breadcrumbItemSelected: root.surfaceSelected
    property alias breadcrumbItemText: root.textSecondary
    property alias breadcrumbItemActiveText: root.trackPlaying
    property alias breadcrumbItemIcon: root.iconSecondary
    property alias breadcrumbItemActiveIcon: root.iconActive
    property alias breadcrumbItemIndicator: root.primary
    property alias breadcrumbItemBorder: root.border
    property alias breadcrumbItemFocus: root.focusRing
    // segmentedItem
    property alias segmentedItemBackground: root.surface
    property alias segmentedItemHover: root.surfaceHover
    property alias segmentedItemPressed: root.surfacePressed
    property alias segmentedItemSelected: root.surfaceSelected
    property alias segmentedItemText: root.textSecondary
    property alias segmentedItemActiveText: root.trackPlaying
    property alias segmentedItemIcon: root.iconSecondary
    property alias segmentedItemActiveIcon: root.iconActive
    property alias segmentedItemIndicator: root.primary
    property alias segmentedItemBorder: root.border
    property alias segmentedItemFocus: root.focusRing
    // filterTab
    property alias filterTabBackground: root.surface
    property alias filterTabHover: root.surfaceHover
    property alias filterTabPressed: root.surfacePressed
    property alias filterTabSelected: root.surfaceSelected
    property alias filterTabText: root.textSecondary
    property alias filterTabActiveText: root.trackPlaying
    property alias filterTabIcon: root.iconSecondary
    property alias filterTabActiveIcon: root.iconActive
    property alias filterTabIndicator: root.primary
    property alias filterTabBorder: root.border
    property alias filterTabFocus: root.focusRing

    // ---- Specialized music and application color aliases ----
    property alias playingTrackBackground: root.trackPlayingBackground
    property alias playingTrackText: root.trackPlaying
    property alias playingTrackIcon: root.trackPlaying
    property alias playingTrackIndicator: root.primary
    property alias trackNumberColor: root.textMuted
    property alias trackDurationColor: root.textSecondary
    property alias trackArtistColor: root.textSecondary
    property alias trackAlbumColor: root.textSecondary
    property alias trackBitrateColor: root.textMuted
    property alias trackExplicitColor: root.explicitContent
    property alias queueCurrentBackground: root.trackPlayingBackground
    property alias queueCurrentText: root.trackPlaying
    property alias queueCurrentIcon: root.trackPlaying
    property alias queueDragIndicator: root.queueDropIndicator
    property alias queueDropTarget: root.selectionBackground
    property alias queueCompletedText: root.textMuted
    property alias queueUpcomingText: root.textPrimary
    property alias lyricsCurrentText: root.lyricsCurrent
    property alias lyricsPreviousText: root.lyricsPast
    property alias lyricsUpcomingText: root.lyricsFuture
    property alias lyricsTranslatedText: root.lyricsTranslation
    property alias lyricsWordHighlight: root.lyricsKaraoke
    property alias lyricsTimecode: root.textMuted
    property alias lyricsSyncMarker: root.primary
    property alias lyricsUnsyncedText: root.textSecondary
    property alias lyricsSelection: root.selectionBackground
    property alias waveformPlayed: root.waveformActive
    property alias waveformUnplayed: root.waveformInactive
    property alias waveformCursor: root.sliderHandle
    property alias waveformClipping: root.danger
    property alias waveformSelection: root.selectionBackground
    property alias spectrumBass: root.visualizerLow
    property alias spectrumMid: root.visualizerMid
    property alias spectrumTreble: root.visualizerHigh
    property alias spectrumPeak: root.visualizerPeak
    property alias spectrumBackground: root.surfaceSunken
    property alias equalizerZeroLine: root.divider
    property alias equalizerPositive: root.success
    property alias equalizerNegative: root.danger
    property alias equalizerBandFill: root.progressFill
    property alias equalizerBandTrack: root.progressTrack
    property alias audioLevelNormal: root.success
    property alias audioLevelWarning: root.warning
    property alias audioLevelClipping: root.danger
    property alias audioLevelPeak: root.visualizerPeak
    property alias volumeMutedIcon: root.iconMuted
    property alias volumeHighIcon: root.iconPrimary
    property alias repeatActiveColor: root.iconActive
    property alias shuffleActiveColor: root.iconActive
    property alias favoriteActiveColor: root.favorite
    property alias favoriteInactiveColor: root.iconMuted
    property alias artworkFallbackBackground: root.artworkPlaceholderStart
    property alias artworkFallbackIcon: root.artworkPlaceholderIcon
    property alias albumArtworkGradientStart: root.albumGradientStart
    property alias albumArtworkGradientEnd: root.albumGradientEnd
    property alias artistArtworkGradientStart: root.artistGradientStart
    property alias artistArtworkGradientEnd: root.artistGradientEnd
    property alias storageUsed: root.primary
    property alias storageAvailable: root.progressTrack
    property alias storageMusic: root.chart1
    property alias storageArtwork: root.chart2
    property alias storageCache: root.chart3
    property alias storageOther: root.chart5
    property alias scanActive: root.networkActivity
    property alias scanDone: root.success
    property alias scanFailed: root.danger
    property alias downloadActive: root.progressFill
    property alias downloadCompleted: root.success
    property alias downloadFailed: root.danger
    property alias downloadPaused: root.warning
    property alias connectionOnline: root.onlineIndicator
    property alias connectionOffline: root.offlineIndicator
    property alias connectionConnecting: root.networkActivity
    property alias connectionError: root.danger
    property alias outputActive: root.iconActive
    property alias outputUnavailable: root.iconDisabled
    property alias castConnected: root.success
    property alias castDisconnected: root.iconMuted
    property alias sleepTimerActive: root.warning
    property alias sleepTimerExpired: root.danger
    property alias playbackError: root.danger
    property alias playbackBuffering: root.networkActivity
    property alias playbackPaused: root.iconMuted
    property alias playbackActive: root.trackPlaying
    property alias radioLive: root.liveIndicator
    property alias radioOffline: root.offlineIndicator
    property alias podcastPlayed: root.textMuted
    property alias podcastUnplayed: root.textPrimary
    property alias settingsToggleOn: root.primary
    property alias settingsToggleOff: root.progressTrack
    property alias settingsToggleHandle: root.switchThumb
    property alias checkBoxChecked: root.primary
    property alias checkBoxUnchecked: root.borderStrong
    property alias checkBoxCheckmark: root.textOnPrimary
    property alias radioChecked: root.primary
    property alias radioUnchecked: root.borderStrong
    property alias switchOn: root.primary
    property alias switchOff: root.progressTrack
    property alias switchHandle: root.switchThumb
    property alias scrollBarHandle: root.scrollHandle
    property alias scrollBarHandleHover: root.scrollHandleHover
    property alias scrollBarTrack: root.scrollTrack
    property alias loadingBase: root.skeletonBase
    property alias loadingHighlight: root.skeletonHighlight
    property alias modalOverlay: root.overlay
    property alias modalShadow: root.shadowStrong
    property alias windowShadow: root.shadow
    property alias snackbarBackground: root.surfaceInverted
    property alias snackbarText: root.textInverted
    property alias snackbarAction: root.invertedAction

    // ---- Responsive layout — logical pixels, based on window width ----
    readonly property int breakpointMobile: 600
    readonly property int breakpointTablet: 1024
    readonly property int breakpointWide: 1440
    readonly property int breakpointUltraWide: 1920
    readonly property bool isMobile: viewportWidth < breakpointMobile
    readonly property bool isTablet: viewportWidth >= breakpointMobile && viewportWidth < breakpointTablet
    readonly property bool isDesktop: viewportWidth >= breakpointTablet
    readonly property bool isWide: viewportWidth >= breakpointWide
    readonly property bool isUltraWide: viewportWidth >= breakpointUltraWide
    readonly property bool isLandscape: viewportWidth > viewportHeight
    readonly property bool isPortrait: !isLandscape
    readonly property bool isShortWindow: viewportHeight < 560
    readonly property bool touchLayout: preferTouch || isMobile
    readonly property bool showSidebar: !isMobile
    readonly property bool showBottomNavigation: isMobile
    readonly property bool showQueueColumn: isWide
    readonly property bool showVolumeSlider: !isMobile
    readonly property bool showTrackAlbumColumn: isDesktop
    readonly property bool showTrackDurationColumn: !isMobile
    readonly property bool showTrackBitrateColumn: isWide
    readonly property bool showMiniPlayer: isMobile
    readonly property bool showNavigationRail: isTablet
    readonly property bool showFullSidebar: isDesktop
    readonly property bool showLyricsColumn: isWide
    readonly property string layoutMode: isMobile ? "mobile" : isTablet ? "tablet" : "desktop"
    readonly property int spacingNone: dp(0)
    readonly property int spacingXxs: dp(2)
    readonly property int spacingXs: dp(4)
    readonly property int spacingSm: dp(8)
    readonly property int spacingMd: dp(12)
    readonly property int spacingLg: dp(16)
    readonly property int spacingXl: dp(24)
    readonly property int spacingXxl: dp(32)
    readonly property int spacing3xl: dp(40)
    readonly property int spacing4xl: dp(48)
    readonly property int radiusNone: dp(0)
    readonly property int radiusXs: dp(4)
    readonly property int radiusSm: dp(6)
    readonly property int radiusMd: dp(10)
    readonly property int radiusLg: dp(14)
    readonly property int radiusXl: dp(20)
    readonly property int radiusXxl: dp(28)
    readonly property int radiusPill: dp(999)
    readonly property int borderWidth: dp(1)
    readonly property int borderWidthStrong: dp(2)
    readonly property int focusRingWidth: dp(2)
    readonly property int iconXs: dp(12)
    readonly property int iconSm: dp(16)
    readonly property int iconMd: dp(20)
    readonly property int iconLg: dp(24)
    readonly property int iconXl: dp(32)
    readonly property int iconXxl: dp(40)
    readonly property int iconHero: dp(64)
    readonly property int artworkTiny: dp(32)
    readonly property int artworkSmall: dp(48)
    readonly property int artworkMedium: dp(64)
    readonly property int artworkLarge: dp(96)
    readonly property int artworkXLarge: dp(128)
    readonly property int minimumWindowWidth: dp(320)
    readonly property int minimumWindowHeight: dp(360)
    readonly property int contentMaxWidth: dp(1600)
    readonly property int scrollbarWidth: dp(6)
    readonly property int scrollbarHoverWidth: dp(10)
    readonly property int sliderTrackHeight: dp(4)
    readonly property int sliderHandleSize: dp(14)
    readonly property int waveformHeight: dp(72)
    readonly property int waveformBarWidth: dp(3)
    readonly property int waveformBarSpacing: dp(2)
    readonly property int visualizerHeight: dp(144)
    readonly property int equalizerBandWidth: dp(32)
    readonly property int equalizerTrackHeight: dp(160)
    readonly property int lyricsLineSpacing: dp(12)
    readonly property int dialogMaxWidth: dp(560)
    readonly property int sheetMaxWidth: dp(640)
    readonly property int toastMaxWidth: dp(420)
    readonly property int queueMinWidth: dp(280)
    readonly property int queueMaxWidth: dp(420)
    readonly property int sidebarMinWidth: dp(200)
    readonly property int sidebarMaxWidth: dp(320)
    readonly property int pagePadding: dp(isMobile ? 12 : isTablet ? 20 : 28)
    readonly property int sectionSpacing: dp(isMobile ? 20 : 28)
    readonly property int contentSpacing: dp(isMobile ? 10 : 16)
    readonly property int sidebarWidth: isMobile ? 0 : dp(isTablet ? 76 : isWide ? 268 : 232)
    readonly property int navigationRailWidth: dp(76)
    readonly property int queueWidth: isWide ? dp(340) : 0
    readonly property int toolbarHeight: dp(touchLayout ? 56 : 48)
    readonly property int titleBarHeight: dp(38)
    readonly property real bottomNavigationHeight: isMobile ? dp(64) + safeAreaBottom : 0
    readonly property int playerBarHeight: dp(isMobile ? 68 : isTablet ? 84 : 92)
    readonly property int miniPlayerHeight: dp(68)
    readonly property int trackRowHeight: dp(touchLayout ? 64 : 52)
    readonly property int queueRowHeight: dp(touchLayout ? 60 : 48)
    readonly property int settingsRowHeight: dp(touchLayout ? 60 : 48)
    readonly property int menuItemHeight: dp(touchLayout ? 48 : 36)
    readonly property int buttonHeight: dp(touchLayout ? 48 : 38)
    readonly property int smallButtonHeight: dp(touchLayout ? 44 : 30)
    readonly property int iconButtonSize: dp(touchLayout ? 48 : 36)
    readonly property int playButtonSize: dp(isMobile ? 64 : 48)
    readonly property int fullPlayerPlayButtonSize: dp(isMobile ? 72 : 80)
    readonly property int touchTargetSize: dp(48)
    readonly property int minimumControlSize: dp(touchLayout ? 48 : 32)
    readonly property int inputHeight: dp(touchLayout ? 48 : 38)
    readonly property int albumCardMinWidth: dp(isMobile ? 136 : 176)
    readonly property int artistCardMinWidth: dp(isMobile ? 120 : 160)
    readonly property int gridSpacing: dp(isMobile ? 12 : 20)
    readonly property int gridColumns: Math.max(1, Math.floor((viewportWidth - sidebarWidth - queueWidth - 2 * pagePadding + gridSpacing) / (albumCardMinWidth + gridSpacing)))
    readonly property real nowPlayingArtworkSize: Math.max(dp(96), Math.min(dp(isMobile ? 340 : 480), viewportWidth - 2 * pagePadding - safeAreaLeft - safeAreaRight, Math.max(dp(96), viewportHeight * 0.48)))
    readonly property int lyricsMaxWidth: dp(720)
    readonly property int seekBarTouchHeight: dp(touchLayout ? 44 : 24)
    readonly property int volumeSliderWidth: dp(isTablet ? 84 : 112)
    readonly property real dialogWidth: Math.min(dialogMaxWidth, Math.max(0, viewportWidth - 2 * pagePadding - safeAreaLeft - safeAreaRight))
    readonly property real usableWidth: Math.max(0, viewportWidth - safeAreaLeft - safeAreaRight)
    readonly property real usableHeight: Math.max(0, viewportHeight - safeAreaTop - safeAreaBottom)

    // ---- Typography and interaction ----
    readonly property string fontFamily: Application.font.family
    readonly property string monoFontFamily: "monospace"
    readonly property int fontSizeXs: sp(11)
    readonly property int fontSizeSm: sp(12)
    readonly property int fontSizeMd: sp(14)
    readonly property int fontSizeLg: sp(16)
    readonly property int fontSizeXl: sp(18)
    readonly property int fontSizeXxl: sp(22)
    readonly property int fontSizeTitle: sp(26)
    readonly property int fontSizeHeading: sp(32)
    readonly property int fontSizeDisplay: sp(40)
    readonly property int fontSizeCaption: sp(12)
    readonly property int fontSizeBody: sp(14)
    readonly property int fontSizeButton: sp(14)
    readonly property int fontSizeTrackTitle: sp(14)
    readonly property int fontSizeTrackArtist: sp(12)
    readonly property int fontSizeAlbumTitle: sp(16)
    readonly property int fontSizePlayerTitle: sp(16)
    readonly property int fontSizePlayerArtist: sp(13)
    readonly property int fontSizeLyrics: sp(24)
    readonly property int fontSizeLyricsTranslation: sp(16)
    readonly property int fontSizeTimecode: sp(12)
    readonly property int fontWeightLight: 300
    readonly property int fontWeightNormal: 400
    readonly property int fontWeightMedium: 500
    readonly property int fontWeightSemibold: 600
    readonly property int fontWeightBold: 700
    readonly property int fontWeightExtraBold: 800
    readonly property int animationInstant: reduceMotion ? 0 : 0
    readonly property int animationFast: reduceMotion ? 0 : 100
    readonly property int animationNormal: reduceMotion ? 0 : 180
    readonly property int animationSlow: reduceMotion ? 0 : 280
    readonly property int animationLong: reduceMotion ? 0 : 420
    readonly property int animationPage: reduceMotion ? 0 : 220
    readonly property int animationTheme: reduceMotion ? 0 : 160
    readonly property int animationHover: reduceMotion ? 0 : 100
    readonly property int animationPress: reduceMotion ? 0 : 80
    readonly property int animationSheet: reduceMotion ? 0 : 240
    readonly property int animationPlayer: reduceMotion ? 0 : 200
    readonly property int animationLyrics: reduceMotion ? 0 : 180
    readonly property int animationArtwork: reduceMotion ? 0 : 260
    readonly property int animationToast: reduceMotion ? 0 : 180
    readonly property int tooltipDelay: 600
    readonly property int tooltipTimeout: 4000
    readonly property int toastTimeout: 3500
    readonly property int searchDebounce: 250
    readonly property int volumeSaveDebounce: 350
    readonly property int lyricsSyncInterval: 100
    readonly property int visualizerUpdateInterval: 33
    readonly property int seekUpdateInterval: 100
    readonly property int longPressInterval: 500
    readonly property int doubleClickInterval: 350
    readonly property real disabledOpacity: 0.5
    readonly property real hoverOpacity: 0.9
    readonly property real pressedOpacity: 0.85
    readonly property real artworkScrimOpacity: 0.48
    readonly property real secondaryOpacity: 0.8
    readonly property real lyricsInactiveOpacity: 0.72
    readonly property real lyricsPastOpacity: 0.85
    readonly property real shadowOpacity: 0.22
    property alias font: root.fontFamily
    property alias fontSize: root.fontSizeBody
    property alias padding: root.pagePadding
    property alias spacing: root.spacingMd
    property alias margin: root.pagePadding
    property alias cornerRadius: root.radiusMd
    property alias buttonRadius: root.radiusMd
    property alias cardRadius: root.radiusLg
    property alias dialogRadius: root.radiusXl
    property alias artworkRadius: root.radiusMd
    property alias albumCardRadius: root.radiusLg
    property alias playerRadius: root.radiusLg
    property alias iconSize: root.iconMd
    property alias controlHeight: root.buttonHeight
    property alias listRowHeight: root.trackRowHeight
    property alias animationDuration: root.animationNormal
    property alias transitionDuration: root.animationPage
    property alias mobile: root.isMobile
    property alias tablet: root.isTablet
    property alias desktop: root.isDesktop
    property alias darkMode: root.isDark
    property alias lightMode: root.isLight
}
