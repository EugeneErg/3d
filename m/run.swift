import Metal
import Foundation
let d = MTLCreateSystemDefaultDevice()!; print("карта", d.name)
for f in try! FileManager.default.contentsOfDirectory(atPath: "m").filter({ $0.hasSuffix(".metal") }).sorted() {
  let s = try! String(contentsOfFile: "m/" + f, encoding: .utf8), o = MTLCompileOptions(); o.preprocessorMacros = ["__wgslMetalAppleGPUFamily": "8" as NSString]
  do { let l = try d.makeLibrary(source: s, options: o); for n in l.functionNames { let q = l.makeFunction(name: n)!; if q.functionType == .kernel { do { _ = try d.makeComputePipelineState(function: q) } catch { print("ПЛОХО сборка", f, "\(error.localizedDescription)".prefix(700)) } } } } catch { print("ПЛОХО", f, "\(error.localizedDescription)".prefix(1500)) }
}
print("всё")
