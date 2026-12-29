// Формы, прошлые пары и касания: читают поиск касаний. У каждого места для тела свой кусок полки, поэтому осколку не надо искать свободное.
@group(0) @binding(2) var<storage, read> shape: array<vec4f>;
@group(0) @binding(3) var<storage, read> links: array<u32>;
@group(0) @binding(5) var<storage, read_write> past: Pairs;
@group(0) @binding(7) var<storage, read_write> touched: array<Touch>;
