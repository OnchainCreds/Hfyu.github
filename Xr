import type React from "react"
import type { Metadata } from "next"
import { Space_Grotesk, Inter } from "next/font/google"
import { Suspense } from "react"
import "./globals.css"
import { Toaster } from "@/components/ui/toaster"
import { CookieConsent } from "@/components/cookie-consent"

const spaceGrotesk = Space_Grotesk({
  subsets: ["latin"],
  display: "swap",
  variable: "--font-space-grotesk",
  weight: ["400", "500", "600", "700"],
})

const inter = Inter({
  subsets: ["latin"],
  display: "swap",
  variable: "--font-inter",
  weight: ["400", "500", "600"],
})

export const metadata: Metadata = {
  title: "Absalex Labs - Research Institution for Cryptographic Truth",
  description:
    "A multidisciplinary research, engineering, and validation institution closing the gap between technological innovation and institutional understanding.",
  openGraph: {
    title: "Absalex Labs - Research Institution for Cryptographic Truth",
    description:
      "A multidisciplinary research, engineering, and validation institution closing the gap between technological innovation and institutional understanding.",
    type: "website",
    locale: "en_US",
    url: "https://absalexlabs.vercel.app",
    siteName: "Absalex Labs",
    images: [
      {
        url: "https://absalexlabs.vercel.app/og-image.jpg",
        width: 1200,
        height: 630,
        alt: "Absalex Labs Logo",
      },
    ],
  },
  twitter: {
    card: "summary_large_image",
    title: "Absalex Labs - Research Institution for Cryptographic Truth",
    description:
      "A multidisciplinary research, engineering, and validation institution closing the gap between technological innovation and institutional understanding.",
    images: ["https://absalexlabs.vercel.app/og-image.jpg"],
  },
  icons: {
    icon: [
      { rel: "icon", url: "/images/absalex-logo.png", type: "image/png" },
      { rel: "apple-touch-icon", url: "/images/absalex-logo.png" },
    ],
  },
    generator: 'v0.app'
}

function ScrollToTop({ children }: { children: React.ReactNode }) {
  return (
    <script
      dangerouslySetInnerHTML={{
        __html: `
          (function() {
            const handleRouteChange = () => {
              window.scrollTo(0, 0);
            };
            window.addEventListener('popstate', handleRouteChange);
            const originalPush = window.history.pushState;
            window.history.pushState = function(...args) {
              window.scrollTo(0, 0);
              return originalPush.apply(window.history, args);
            };
          })();
        `,
      }}
    />
  )
}

export default function RootLayout({
  children,
}: Readonly<{
  children: React.ReactNode
}>) {
  return (
    <html lang="en" className="dark">
      <head>
        <meta name="theme-color" content="#000000" />
        <meta name="apple-mobile-web-app-capable" content="yes" />
        <meta name="apple-mobile-web-app-status-bar-style" content="black-translucent" />
        <meta name="apple-mobile-web-app-title" content="Absalex Labs" />
      </head>
      <body className={`font-sans ${spaceGrotesk.variable} ${inter.variable} antialiased`}>
        <Suspense fallback={null}>{children}</Suspense>
        <ScrollToTop>{children}</ScrollToTop>
        <Toaster />
        <CookieConsent />
      </body>
    </html>
  )
}
