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
