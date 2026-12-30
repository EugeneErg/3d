// Открывает страницу в настоящем WebKit – том же, что в Safari, – и печатает, что ответила проверка.
// swift scripts/apple/webkit.swift страница.html "код, который возвращает строку"
import Cocoa
import WebKit
let page = CommandLine.arguments[1], task = CommandLine.arguments[2]
func tell(_ s: String) { print(s); for l in s.split(separator: "\n").prefix(9) { print("::notice::\(l.prefix(900))") }; fflush(stdout) }
class Watch: NSObject, WKNavigationDelegate, WKScriptMessageHandler {
  func userContentController(_ c: WKUserContentController, didReceive m: WKScriptMessage) { print("консоль:", m.body); if "\(m.body)".hasPrefix("защищена") { print("::notice::\(m.body)") }; fflush(stdout) }
  func webView(_ w: WKWebView, didFinish n: WKNavigation!) {
    Task { @MainActor in
      do { let r = try await w.callAsyncJavaScript("console.log('защищена', isSecureContext, 'WebGPU', !!navigator.gpu, 'карта', !!(await navigator.gpu?.requestAdapter()));" + task, arguments: [:], in: nil, contentWorld: .page); tell("ИТОГ " + String(describing: r ?? "пусто")) } catch { tell("СБОЙ \(error)") }
      exit(0)
    }
  }
  func webViewWebContentProcessDidTerminate(_ w: WKWebView) { tell("СБОЙ процесс страницы упал"); exit(1) }
}
let app = NSApplication.shared, watch = Watch(), config = WKWebViewConfiguration()
config.userContentController.add(watch, name: "say")
config.userContentController.addUserScript(WKUserScript(source: "for (const k of ['log','error','warn']) { const was = console[k]; console[k] = (...a) => { webkit.messageHandlers.say.postMessage(a.map(String).join(' ').slice(0, 2000)); was.apply(console, a); }; }", injectionTime: .atDocumentStart, forMainFrameOnly: true))
// В окне приложения WebGPU бывает выключен, хотя в самом Safari включён. Включаем тот же признак.
if let all = (WKPreferences.self as AnyObject).perform(NSSelectorFromString("_features"))?.takeUnretainedValue() as? [NSObject] {
  let set = NSSelectorFromString("_setEnabled:forFeature:"), body = class_getMethodImplementation(WKPreferences.self, set)
  typealias Set = @convention(c) (AnyObject, Selector, Bool, AnyObject) -> Void
  for f in all { if let key = f.value(forKey: "key") as? String, key.hasPrefix("WebGPU") { print("признак", key); unsafeBitCast(body, to: Set.self)(config.preferences, set, true, f) } }
}
let view = WKWebView(frame: NSRect(x: 0, y: 0, width: 390, height: 700), configuration: config)
let window = NSWindow(contentRect: view.frame, styleMask: [.titled], backing: .buffered, defer: false)
window.contentView = view; window.orderFront(nil); view.navigationDelegate = watch
view.loadHTMLString(try! String(contentsOfFile: page, encoding: .utf8), baseURL: URL(string: "https://localhost/"))
DispatchQueue.main.asyncAfter(deadline: .now() + 240) { tell("СБОЙ не дождались"); exit(2) }
app.setActivationPolicy(.accessory); app.run()
