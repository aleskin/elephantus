#!/usr/bin/env python3
"""Child's drawing + brief -> Together AI or fal.ai -> candidate pictures (CEL-00067-03, CEL-00139).

  art.py models                         image models in Together with prices
  art.py gen OBJ [--model M] [--n N]    one model, N pictures
  art.py compare OBJ [--models a,b]     the same drawing through several models + contact sheet
  art.py sheet OBJ                      contact sheet again from what is in candidates/
  art.py all [--only a,b] [--n N]       default model, every object that has a brief
  art.py pick OBJ FILE                  the chosen candidate -> art/<OBJ>/out/<OBJ>.jpg (in git)
  art.py cut OBJ [--src F]              figures on a plain background -> assets/sprites/<OBJ>/NN.png
         [--crop x0,y0,x1,y1] [--holes T]  only a part of the picture; clear closed gaps too
         [--whole]                         the whole picture with its background -> 01.png

Inputs:  drawings from the '## Source' list of art/<OBJ>/brief.md, else art/original/<OBJ>.jpg,
         else none (text only); --src overrides. art/<OBJ>/brief.md (prompt), art/style.md (rules),
         art/models.txt (how each model takes the drawing, `provider = fal` for fal.ai),
         .env (TOGETHER_API_KEY, FAL_KEY).
Outputs: art/<OBJ>/candidates/<model>/*.png, art/<OBJ>/candidates/index.html (+ sheet.png),
         art/<OBJ>/prompts/<date>.txt (what was asked, kept in git).
Only the standard library is needed; Pillow, if present, also makes sheet.png.
"""

import argparse
import base64
import datetime
import html
import json
import os
import re
import sys
import time
import urllib.error
import urllib.request
from array import array
from collections import deque
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ART = os.path.join(ROOT, "art")
API = "https://api.together.xyz/v1"
FAL_API = "https://fal.run/"


def read_kv(path):
    sections = []
    current = None
    with open(path, encoding="utf-8") as f:
        for raw in f:
            line = raw.strip()
            if not line or line.startswith("#"):
                continue
            if line.startswith("[") and line.endswith("]"):
                current = {"id": line[1:-1]}
                sections.append(current)
            elif current is not None and "=" in line:
                key, value = line.split("=", 1)
                current[key.strip()] = value.strip()
    return sections


def api_key(name="TOGETHER_API_KEY"):
    key = os.environ.get(name, "")
    env = os.path.join(ROOT, ".env")
    if not key and os.path.exists(env):
        with open(env, encoding="utf-8") as f:
            for line in f:
                if line.startswith(name + "="):
                    key = line.split("=", 1)[1].strip().strip('"').strip("'")
    if not key:
        sys.exit(f"art: no {name} - copy .env.example to .env and put the key there")
    return key


def request(method, path, body=None, timeout=300):
    data = json.dumps(body).encode() if body is not None else None
    req = urllib.request.Request(
        API + path,
        data=data,
        method=method,
        headers={
            "Authorization": "Bearer " + api_key(),
            "Content-Type": "application/json",
            "User-Agent": "elephantus-art/1",
        },
    )
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        return json.load(resp)


def fal_request(endpoint, body, timeout=300):
    req = urllib.request.Request(
        FAL_API + endpoint,
        data=json.dumps(body).encode(),
        method="POST",
        headers={
            "Authorization": "Key " + api_key("FAL_KEY"),
            "Content-Type": "application/json",
            "User-Agent": "elephantus-art/1",
        },
    )
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        return json.load(resp)


def slug(model_id, model=None):
    if model and model.get("slug"):
        return model["slug"]
    return re.sub(r"[^A-Za-z0-9.-]+", "_", model_id.split("/")[-1])


def brief_prompt(obj):
    path = os.path.join(ART, obj, "brief.md")
    if not os.path.exists(path):
        sys.exit(f"art: no {os.path.relpath(path, ROOT)} - write the brief first")
    with open(path, encoding="utf-8") as f:
        text = f.read()
    section = re.search(r"^## Prompt.*?$(.*?)(?=^## |\Z)", text, re.M | re.S)
    if not section:
        sys.exit(f"art: {os.path.relpath(path, ROOT)} has no '## Prompt' section")
    lines = [l[1:].strip() for l in section.group(1).splitlines() if l.startswith(">")]
    return " ".join(l for l in lines if l)


def brief_sources(obj):
    with open(os.path.join(ART, obj, "brief.md"), encoding="utf-8") as f:
        text = f.read()
    section = re.search(r"^## Source.*?$(.*?)(?=^## |\Z)", text, re.M | re.S)
    if not section:
        return None
    sources = []
    for line in section.group(1).splitlines():
        found = re.match(r"\s*-\s*`([^`]+)`", line)
        if not found:
            continue
        path = os.path.join(ART, found.group(1))
        if os.path.exists(path):
            sources.append(path)
        elif found.group(1).startswith("private/"):
            print(f"art: {found.group(1)} is not on this computer - skipped")
        else:
            sys.exit(f"art: {obj}/brief.md lists {found.group(1)}, but there is no such file")
    return sources


def style_rules():
    path = os.path.join(ART, "style.md")
    if not os.path.exists(path):
        return ""
    with open(path, encoding="utf-8") as f:
        text = f.read()
    section = re.search(r"^## Правила для ИИ-художника.*?$(.*?)(?=^## |\Z)", text, re.M | re.S)
    if not section:
        return ""
    lines = [l.strip()[1:].strip() for l in section.group(1).splitlines() if l.strip().startswith("-")]
    return " ".join(lines)


def data_uri(path):
    ext = os.path.splitext(path)[1].lower().lstrip(".")
    mime = "image/png" if ext == "png" else "image/jpeg"
    with open(path, "rb") as f:
        return f"data:{mime};base64," + base64.b64encode(f.read()).decode()


def model_table():
    return {m["id"]: m for m in read_kv(os.path.join(ART, "models.txt"))}


def fal_body(model, prompt, srcs):
    width, height = (int(v) for v in model.get("size", "1024x1024").split("x"))
    body = {
        "prompt": prompt,
        "image_size": {"width": width, "height": height},
        "num_images": 1,
        "output_format": "png",
        "enable_safety_checker": True,
    }
    if srcs:
        limit = int(model.get("refs", len(srcs)))
        if len(srcs) > limit:
            print(f"art: {model['id']} takes at most {limit} drawings - the rest are skipped")
        body["image_urls"] = [data_uri(src) for src in srcs[:limit]]
        return model["id"] + "/" + model.get("edit", "edit"), body
    return model["id"] + "/" + model.get("text", "text-to-image"), body


def together_body(model, prompt, srcs):
    width, height = (int(v) for v in model.get("size", "1024x1024").split("x"))
    body = {
        "model": model["id"],
        "prompt": prompt,
        "width": width,
        "height": height,
        "n": 1,
        "response_format": "base64",
        "output_format": "png",
    }
    if srcs and model.get("input", "reference_images") == "image_url":
        body["image_url"] = data_uri(srcs[0])
    elif srcs:
        limit = int(model.get("refs", len(srcs)))
        if len(srcs) > limit:
            print(f"art: {model['id']} takes at most {limit} drawings - the rest are skipped")
        body["reference_images"] = [data_uri(src) for src in srcs[:limit]]
    return body


def save_image(item, path):
    """Saves one picture of an answer: base64, a data: link or a web link. False - no picture."""
    url = item.get("url") or ""
    encoded = item.get("b64_json") or (url.split(",", 1)[1] if url.startswith("data:") else "")
    if encoded:
        with open(path, "wb") as f:
            f.write(base64.b64decode(encoded))
    elif url:
        urllib.request.urlretrieve(url, path)
    return bool(encoded or url)


def generate(model, prompt, srcs, out_dir, n, seed):
    if model.get("provider") == "fal":
        endpoint, body = fal_body(model, prompt, srcs)
        ask, pictures = (lambda: fal_request(endpoint, body)), "images"
    else:
        body = together_body(model, prompt, srcs)
        ask, pictures = (lambda: request("POST", "/images/generations", body)), "data"
    os.makedirs(out_dir, exist_ok=True)
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    files = []
    started = time.time()
    for i in range(n):
        if seed is not None:
            body["seed"] = seed + i
        try:
            result = ask()
        except urllib.error.HTTPError as e:
            return files, f"HTTP {e.code}: {e.read().decode(errors='replace')[:300]}", 0.0
        except (urllib.error.URLError, TimeoutError) as e:
            return files, f"network: {e}", 0.0
        for k, item in enumerate(result.get(pictures, [])):
            path = os.path.join(out_dir, f"{stamp}-{i + 1}{'-' + str(k + 1) if k else ''}.png")
            if save_image(item, path):
                files.append(path)
    return files, None, time.time() - started


def show_sources(srcs):
    return ", ".join(os.path.relpath(src, ROOT) for src in srcs) if srcs else "none (text only)"


def log_prompt(obj, srcs, prompt, runs):
    folder = os.path.join(ART, obj, "prompts")
    os.makedirs(folder, exist_ok=True)
    now = datetime.datetime.now()
    path = os.path.join(folder, now.strftime("%Y-%m-%d") + ".txt")
    with open(path, "a", encoding="utf-8") as f:
        f.write(f"[{now.strftime('%Y-%m-%d %H:%M')}]\n")
        f.write(f"source = {show_sources(srcs)}\n")
        f.write(f"prompt = {prompt}\n")
        for model_id, count, error in runs:
            f.write(f"model = {model_id}: {error if error else str(count) + ' picture(s)'}\n")
        f.write("\n")
    return path


def contact_sheet(obj, srcs, results):
    folder = os.path.join(ART, obj, "candidates")
    os.makedirs(folder, exist_ok=True)
    cells = [("drawing", os.path.relpath(src, folder), os.path.relpath(src, ROOT)) for src in srcs]
    for model_id, files, error, seconds in results:
        if error:
            cells.append((model_id, None, error))
    for name in sorted(os.listdir(folder)):
        sub = os.path.join(folder, name)
        if not os.path.isdir(sub):
            continue
        for picture in sorted(os.listdir(sub)):
            if picture.endswith(".png"):
                cells.append((name, os.path.join(name, picture), picture[:-4]))
    rows = []
    for title, image, note in cells:
        img = f'<img src="{html.escape(image)}">' if image else ""
        rows.append(
            f'<figure>{img}<figcaption><b>{html.escape(title)}</b><br>'
            f"{html.escape(note)}</figcaption></figure>"
        )
    page = (
        "<!doctype html><meta charset=utf-8><title>" + html.escape(obj) + "</title>"
        "<style>body{font-family:sans-serif;background:#eee;display:flex;flex-wrap:wrap;gap:12px}"
        "figure{background:#fff;margin:0;padding:8px;width:360px}"
        "img{width:360px;height:360px;object-fit:contain}figcaption{font-size:13px}</style>"
        + "".join(rows)
    )
    index = os.path.join(folder, "index.html")
    with open(index, "w", encoding="utf-8") as f:
        f.write(page)
    try:
        from PIL import Image, ImageDraw
    except ImportError:
        return index, None
    pictures = [(t, os.path.join(folder, i)) for t, i, _ in cells if i]
    size, label, cols = 360, 28, 4
    rows_n = (len(pictures) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * size, rows_n * (size + label)), "white")
    draw = ImageDraw.Draw(sheet)
    for k, (title, path) in enumerate(pictures):
        picture = Image.open(path).convert("RGB")
        picture.thumbnail((size, size))
        x, y = (k % cols) * size, (k // cols) * (size + label)
        sheet.paste(picture, (x + (size - picture.width) // 2, y))
        draw.text((x + 6, y + size + 6), title.split("/")[-1], fill="black")
    png = os.path.join(folder, "sheet.png")
    sheet.save(png)
    return index, png


def cmd_models(_args):
    known = model_table()
    models = request("GET", "/models")
    models = models if isinstance(models, list) else models.get("data", [])
    for m in sorted((m for m in models if m.get("type") == "image"), key=lambda m: m["id"]):
        pricing = m.get("pricing", {})
        pixel, image = pricing.get("image_pixel"), pricing.get("image")
        if isinstance(pixel, dict):
            price = f"${pixel.get('price_per_megapixel')}/Mpx"
        elif isinstance(image, dict):
            price = f"${image.get('example_price')}"
        else:
            price = "?"
        mark = "*" if m["id"] in known else " "
        print(f"{mark} {m['id']:<45} {price}")
    print("\n* - described in art/models.txt")


def resolve(obj, src):
    prompt = brief_prompt(obj)
    if src:
        if not os.path.exists(src):
            sys.exit(f"art: no drawing {src}")
        srcs = [src]
    else:
        srcs = brief_sources(obj)
        if srcs is None:
            default = os.path.join(ART, "original", obj + ".jpg")
            srcs = [default] if os.path.exists(default) else []
    return srcs, (prompt + " " + style_rules()).strip()


def run(obj, src, model_ids, n, seed):
    srcs, prompt = resolve(obj, src)
    table = model_table()
    models = [table.get(m, {"id": m}) for m in model_ids]
    cost = sum(float(m.get("price", 0.05)) for m in models) * n
    print(f"art: {obj} <- {show_sources(srcs)}, {len(models)} model(s) x {n}, ~${cost:.2f}")
    print(f"art: prompt: {prompt}")
    out = os.path.join(ART, obj, "candidates")

    def one(model):
        files, error, seconds = generate(model, prompt, srcs, os.path.join(out, slug(model["id"], model)), n, seed)
        status = error if error else f"{len(files)} picture(s), {seconds:.0f} s"
        print(f"  {obj} / {model['id']}: {status}", flush=True)
        return model["id"], files, error, seconds

    with ThreadPoolExecutor(max_workers=4) as pool:
        results = list(pool.map(one, models))
    log = log_prompt(obj, srcs, prompt, [(m, len(f), e) for m, f, e, _ in results])
    index, png = contact_sheet(obj, srcs, results)
    print(f"art: prompt log  {os.path.relpath(log, ROOT)}")
    print(f"art: open        {os.path.relpath(index, ROOT)}")
    if png:
        print(f"art: sheet       {os.path.relpath(png, ROOT)}")
    return 0 if any(f for _, f, _, _ in results) else 1


def cmd_sheet(args):
    srcs, _ = resolve(args.obj, args.src)
    index, png = contact_sheet(args.obj, srcs, [])
    print(f"art: open        {os.path.relpath(index, ROOT)}")
    if png:
        print(f"art: sheet       {os.path.relpath(png, ROOT)}")


def default_model():
    defaults = [m["id"] for m in read_kv(os.path.join(ART, "models.txt")) if m.get("default") == "yes"]
    if not defaults:
        sys.exit("art: no MODEL= and no 'default = yes' in art/models.txt")
    return defaults[0]


def cmd_gen(args):
    return run(args.obj, args.src, [args.model or default_model()], args.n, args.seed)


def cmd_all(args):
    objs = sorted(d for d in os.listdir(ART) if os.path.exists(os.path.join(ART, d, "brief.md")))
    if args.only:
        wanted = [o.strip() for o in args.only.split(",") if o.strip()]
        missing = [o for o in wanted if o not in objs]
        if missing:
            sys.exit(f"art: no brief for {', '.join(missing)}")
        objs = wanted
    model = args.model or default_model()
    print(f"art: {len(objs)} object(s) through {model}: {', '.join(objs)}")
    with ThreadPoolExecutor(max_workers=4) as pool:
        codes = list(pool.map(lambda o: run(o, None, [model], args.n, args.seed), objs))
    failed = [o for o, code in zip(objs, codes) if code]
    if failed:
        print(f"art: no pictures for {', '.join(failed)}")
    return 1 if failed else 0


def cmd_compare(args):
    if args.models:
        ids = [m.strip() for m in args.models.split(",") if m.strip()]
    else:
        ids = [m["id"] for m in read_kv(os.path.join(ART, "models.txt")) if m.get("compare") == "yes"]
    return run(args.obj, args.src, ids, args.n, args.seed)


def need_pillow():
    try:
        from PIL import Image  # noqa: F401
    except ImportError:
        sys.exit("art: this needs Pillow - pip install pillow (or apt install python3-pil)")


def out_picture(obj):
    out = os.path.join(ART, obj, "out")
    files = sorted(f for f in os.listdir(out) if f.lower().endswith((".png", ".jpg"))) if os.path.isdir(out) else []
    if not files:
        sys.exit(f"art: nothing in art/{obj}/out/ - pick a picture first: make art-pick OBJ={obj} FILE=...")
    return os.path.join(out, files[0])


def cmd_pick(args):
    need_pillow()
    from PIL import Image

    if not os.path.exists(args.file):
        sys.exit(f"art: no {args.file}")
    out = os.path.join(ART, args.obj, "out")
    os.makedirs(out, exist_ok=True)
    for old in os.listdir(out):
        if old.lower().endswith((".png", ".jpg")):
            os.remove(os.path.join(out, old))
    picture = Image.open(args.file).convert("RGB")
    picture.thumbnail((1536, 1536))
    path = os.path.join(out, f"{args.obj}.jpg")
    picture.save(path, quality=90)
    print(f"art: picked      {os.path.relpath(path, ROOT)} (from {os.path.relpath(args.file, ROOT)})")


def background_mask(picture, tolerance, step):
    """The background grows in from the border while neighbours stay alike (`step`): soft
    shadows and a vignette join it, the figure's edge stops it. `tolerance` keeps it near the
    border colour."""
    width, height = picture.size
    pixels = picture.load()
    border = [pixels[x, y] for x in range(0, width, 4) for y in (0, height - 1)]
    border += [pixels[x, y] for y in range(0, height, 4) for x in (0, width - 1)]
    back = tuple(sorted(c[i] for c in border)[len(border) // 2] for i in range(3))
    limit = tolerance * tolerance
    near = step * step

    def alike(a, b, most):
        return sum((a[i] - b[i]) ** 2 for i in range(3)) <= most

    mask = bytearray(width * height)
    queue = deque()
    for x in range(width):
        for y in (0, height - 1):
            queue.append((x, y, pixels[x, y]))
    for y in range(height):
        for x in (0, width - 1):
            queue.append((x, y, pixels[x, y]))
    while queue:
        x, y, came = queue.popleft()
        i = y * width + x
        if mask[i]:
            continue
        c = pixels[x, y]
        if not alike(c, came, near) or not alike(c, back, limit):
            continue
        mask[i] = 1
        if x > 0:
            queue.append((x - 1, y, c))
        if x < width - 1:
            queue.append((x + 1, y, c))
        if y > 0:
            queue.append((x, y - 1, c))
        if y < height - 1:
            queue.append((x, y + 1, c))
    return mask


def neighbours(i, width, count):
    """The pixels left, right, above and below pixel `i` of a picture of `count` pixels."""
    x = i % width
    if x > 0:
        yield i - 1
    if x < width - 1:
        yield i + 1
    if i >= width:
        yield i - width
    if i + width < count:
        yield i + width


def is_shadow(c, colour, cool, dark):
    """Greyish or warm: `colour` at most between the strongest and the weakest channel, blue at
    most `cool` over red, no channel under `dark`."""
    return max(c) - min(c) <= colour and c[2] <= c[0] + cool and min(c) >= dark


def clear_floor_shadow(picture, mask, args):
    """Below `args.floor` (a part of the height) the background also takes the shadows it touches.
    From there it climbs on where the picture is smooth: the light between the legs."""
    width, height = picture.size
    pixels = list(picture.getdata())
    top = round(args.floor * height) * width
    climb = args.climb

    def reached(i, j):
        if j >= top:
            return True
        step = sum((pixels[i][k] - pixels[j][k]) ** 2 for k in range(3))
        return climb > 0 and step <= climb * climb

    queue = deque(i for i in range(top, len(pixels)) if mask[i])
    while queue:
        i = queue.popleft()
        for j in neighbours(i, width, len(pixels)):
            if not mask[j] and is_shadow(pixels[j], args.shadow, args.cool, args.dark) and reached(i, j):
                mask[j] = 1
                queue.append(j)


def clear_fringe(mask, light, width, depth):
    """The light rim the background growth left around the figure, at most `depth` pixels."""
    edge = [i for i in range(len(mask)) if mask[i]]
    for _ in range(depth):
        rim = []
        for i in edge:
            for j in neighbours(i, width, len(mask)):
                if light[j] and not mask[j]:
                    mask[j] = 1
                    rim.append(j)
        edge = rim


def light_spot(start, light, seen, width):
    """The pixels of `light` connected to `start`; marks them in `seen`."""
    seen[start] = 1
    spot = [start]
    for i in spot:
        for j in neighbours(i, width, len(light)):
            if light[j] and not seen[j]:
                seen[j] = 1
                spot.append(j)
    return spot


def clear_gaps(mask, light, width, min_area):
    """Closed gaps of at least `min_area` pixels where `light` is set - the backdrop between the
    legs - become background; smaller light spots (an eye's glint, a tusk) stay."""
    seen = bytearray(mask)
    for start in range(len(mask)):
        if seen[start] or not light[start]:
            continue
        spot = light_spot(start, light, seen, width)
        if len(spot) >= min_area:
            for i in spot:
                mask[i] = 1


def warm_mask(picture, floor, warm):
    """Background of a warm grey figure on a cool backdrop, told apart by the tint: brightness
    alone eats the lit side of the cloth. Red over green by `warm` or less is the backdrop; below
    `floor` (a part of the height) everything grey is the shadow."""
    from PIL import ImageFilter

    width, height = picture.size
    top = round(floor * height) * width
    back = bytearray(
        max(c) - min(c) <= 45 if i >= top else
        c[0] - c[1] <= warm and max(c) - min(c) <= 22 and min(c) >= 185
        for i, c in enumerate(picture.filter(ImageFilter.GaussianBlur(1.5)).getdata()))
    mask = bytearray(width * height)
    clear_gaps(mask, back, width, width * height // 4000)
    return mask


def fill_holes(picture, mask, tolerance):
    """Closed gaps the colour of the background (a cup handle) become background too."""
    width, height = picture.size
    pixels = picture.load()
    back = [pixels[i % width, i // width] for i in range(0, width * height, 97) if mask[i]]
    if not back:
        return
    back = tuple(sorted(c[k] for c in back)[len(back) // 2] for k in range(3))
    limit = tolerance * tolerance
    for i in range(width * height):
        c = pixels[i % width, i // width]
        if not mask[i] and sum((c[k] - back[k]) ** 2 for k in range(3)) <= limit:
            mask[i] = 1


def figures(mask, width, height, min_area):
    """Boxes of the figures, top row first, and the figure id of every pixel (0 - background),
    so a sprite keeps only its own figure, not the bits of neighbours inside its box."""
    label = array("i", bytes(4 * width * height))
    boxes = []
    for start in range(width * height):
        if mask[start] or label[start]:
            continue
        figure = len(boxes) + 1
        label[start] = figure
        queue = deque([start])
        area, x0, y0, x1, y1 = 0, width, height, 0, 0
        while queue:
            i = queue.popleft()
            x, y = i % width, i // width
            area += 1
            x0, y0, x1, y1 = min(x0, x), min(y0, y), max(x1, x), max(y1, y)
            for j in (i - 1 if x > 0 else -1, i + 1 if x < width - 1 else -1,
                      i - width if y > 0 else -1, i + width if y < height - 1 else -1):
                if j >= 0 and not mask[j] and not label[j]:
                    label[j] = figure
                    queue.append(j)
        boxes.append((x0, y0, x1 + 1, y1 + 1, figure, area))
    boxes = [b[:5] for b in boxes if b[5] >= min_area]
    rows = []
    for box in sorted(boxes, key=lambda b: (b[1] + b[3]) / 2):
        middle = (box[1] + box[3]) / 2
        if rows and abs(middle - rows[-1][0]) < (box[3] - box[1]) / 2:
            rows[-1][1].append(box)
        else:
            rows.append([middle, [box]])
    return [box for _, row in rows for box in sorted(row)], label


def cut_mask(picture, args):
    mask = background_mask(picture, args.tolerance, args.step)
    if args.floor:
        clear_floor_shadow(picture, mask, args)
    if args.holes:
        fill_holes(picture, mask, args.holes)
    return mask


def cloth_texture(picture, size):
    """A grey square of the cloth without its light and shade, to multiply colours by; its
    average is close to white. The game repeats it mirrored, so the edges need not match."""
    from PIL import Image, ImageChops, ImageFilter, ImageOps

    side = min(picture.size)
    grey = picture.crop((0, 0, side, side)).convert("L").resize((size, size), Image.LANCZOS)
    detail = ImageChops.subtract(grey, grey.filter(ImageFilter.GaussianBlur(size / 24)), offset=128)
    detail = ImageOps.autocontrast(detail, cutoff=1)
    mean = sum(detail.getdata()) / (size * size)
    return detail.point(lambda v: max(0, min(255, round(238 + (v - mean) * 0.3))))


def crop_part(picture, crop):
    """`crop` - "x0,y0,x1,y1" as parts of the picture."""
    x0, y0, x1, y1 = (float(v) for v in crop.split(","))
    w, h = picture.size
    return picture.crop((round(x0 * w), round(y0 * h), round(x1 * w), round(y1 * h)))


def empty_sprites(obj):
    """The folder for the sprites of `obj`, without the old ones."""
    out = os.path.join(ROOT, "assets", "sprites", obj)
    os.makedirs(out, exist_ok=True)
    for old in os.listdir(out):
        if old.endswith((".png", ".jpg")):
            os.remove(os.path.join(out, old))
    return out


def lift_figure(picture, label, box):
    """One figure of the picture on a transparent background, its edge softened."""
    from PIL import Image, ImageFilter

    x0, y0, x1, y1, figure_id = box
    width = picture.width
    own = bytes(255 if label[y * width + x] == figure_id else 0
                for y in range(y0, y1) for x in range(x0, x1))
    alpha = Image.frombytes("L", (x1 - x0, y1 - y0), own)
    alpha = alpha.filter(ImageFilter.MinFilter(3)).filter(ImageFilter.GaussianBlur(0.8))
    figure = picture.crop((x0, y0, x1, y1)).convert("RGBA")
    figure.putalpha(alpha)
    return figure


def stand_on(figure, foot):
    """Pads the figure so that its feet, `foot` of the width from the left, are in the middle."""
    from PIL import Image

    x = round(foot * figure.width)
    half = max(x, figure.width - x)
    padded = Image.new("RGBA", (2 * half, figure.height))
    padded.paste(figure, (half - x, 0))
    return padded


def cut_cell(obj, cell, pixels):
    """One pose of cells.txt: the biggest figure of its part of the sheet, `metres` high."""
    from PIL import Image, ImageFilter

    args = argparse.Namespace(tolerance=int(cell.get("tolerance", 120)), step=int(cell.get("step", 8)),
                              floor=float(cell.get("floor", 0)), shadow=int(cell.get("shadow", 40)),
                              climb=int(cell.get("climb", cell.get("step", 8))), cool=12, dark=int(cell.get("dark", 0)), holes=0)
    picture = Image.open(os.path.join(ART, obj, "out", cell["sheet"])).convert("RGB")
    picture = crop_part(picture, cell["crop"])
    if "warm" in cell:
        mask = warm_mask(picture, args.floor, int(cell["warm"]))
    else:
        mask = cut_mask(picture, args)
        backdrop = int(cell.get("backdrop", 215))
        light = bytearray(min(c) >= backdrop and max(c) - min(c) <= args.shadow for c in picture.getdata())
        clear_fringe(mask, light, picture.width, 6)
        top = round(float(cell.get("gaps", 0)) * picture.height) * picture.width
        light[:top] = bytes(top)
        clear_gaps(mask, light, picture.width, picture.width * picture.height // 700)
    boxes, label = figures(mask, *picture.size, picture.width * picture.height // 50)
    if not boxes:
        sys.exit(f"art: no figure in [{cell['id']}] of art/{obj}/cells.txt")
    box = max(boxes, key=lambda b: (b[2] - b[0]) * (b[3] - b[1]))
    figure = lift_figure(picture, label, box)
    figure.putalpha(figure.getchannel("A").filter(ImageFilter.MedianFilter(7)))
    height = round(float(cell["metres"]) * pixels)
    figure = figure.resize((round(figure.width * height / figure.height), height), Image.LANCZOS)
    return stand_on(figure, float(cell.get("foot", 0.5)))


def cut_cells(obj, path):
    """Poses of one character from several sheets, named as their sections in cells.txt."""
    settings, *cells = read_kv(path)
    pixels = int(settings["pixels_per_metre"])
    sprites = [(cell["id"], cut_cell(obj, cell, pixels)) for cell in cells]
    out = empty_sprites(obj)
    for name, sprite in sprites:
        sprite.save(os.path.join(out, name + ".png"), optimize=True)
    print(f"art: cut         {len(sprites)} pose(s) -> {os.path.relpath(out, ROOT)}/")


def cmd_cut(args):
    need_pillow()
    from PIL import Image

    cells = os.path.join(ART, args.obj, "cells.txt")
    if os.path.exists(cells):
        cut_cells(args.obj, cells)
        return

    src = args.src or out_picture(args.obj)
    picture = Image.open(src).convert("RGB")
    if args.crop:
        picture = crop_part(picture, args.crop)
    if args.cloth:
        cloth_texture(picture, args.height).save(os.path.join(empty_sprites(args.obj), "01.png"))
        print(f"art: cloth       {os.path.relpath(src, ROOT)} -> assets/sprites/{args.obj}/01.png")
        return
    if args.whole:
        out = empty_sprites(args.obj)
        picture.thumbnail((args.height * 4, args.height))
        picture.save(os.path.join(out, "01.png"), optimize=True)
        print(f"art: whole       {os.path.relpath(src, ROOT)} -> {os.path.relpath(out, ROOT)}/01.png")
        return
    picture.thumbnail((1024, 1024))
    width, height = picture.size
    mask = cut_mask(picture, args)
    boxes, label = figures(mask, width, height, int(width * height * args.min_area))
    if not boxes:
        sys.exit(f"art: no figures found in {os.path.relpath(src, ROOT)}")
    out = empty_sprites(args.obj)
    for number, box in enumerate(boxes, 1):
        figure = lift_figure(picture, label, box)
        scale = args.height / figure.height
        if scale < 1:
            figure = figure.resize((max(1, round(figure.width * scale)), args.height), Image.LANCZOS)
        figure.save(os.path.join(out, f"{number:02d}.png"), optimize=True)
    print(f"art: cut         {len(boxes)} figure(s) from {os.path.relpath(src, ROOT)} "
          f"-> {os.path.relpath(out, ROOT)}/")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="cmd", required=True)
    sub.add_parser("models").set_defaults(func=cmd_models)
    p = sub.add_parser("pick")
    p.add_argument("obj")
    p.add_argument("file")
    p.set_defaults(func=cmd_pick)
    p = sub.add_parser("cut")
    p.add_argument("obj")
    p.add_argument("--src")
    p.add_argument("--height", type=int, default=160)
    p.add_argument("--tolerance", type=int, default=120)
    p.add_argument("--step", type=int, default=8)
    p.add_argument("--crop", help="x0,y0,x1,y1 as parts of the picture, e.g. 0.5,0,1,1")
    p.add_argument("--whole", action="store_true", help="keep the whole picture, background and all")
    p.add_argument("--cloth", action="store_true", help="make a texture of the cloth, --height wide")
    p.add_argument("--holes", type=int, default=0, help="also clear closed gaps this close to the background")
    p.add_argument("--floor", type=float, default=0, help="clear shadows below this part of the height")
    p.add_argument("--shadow", type=int, default=40, help="how colourful a shadow may be, with --floor")
    p.add_argument("--cool", type=int, default=4, help="how much bluer than red a shadow may be")
    p.add_argument("--dark", type=int, default=0, help="a shadow is not darker than this")
    p.add_argument("--climb", type=int, default=8, help="how smooth a shadow above --floor has to be; 0 - leave it")
    p.add_argument("--min-area", type=float, default=0.004)
    p.set_defaults(func=cmd_cut)
    p = sub.add_parser("sheet")
    p.add_argument("obj")
    p.add_argument("--src")
    p.set_defaults(func=cmd_sheet)
    for name, func in (("gen", cmd_gen), ("compare", cmd_compare), ("all", cmd_all)):
        p = sub.add_parser(name)
        if name == "all":
            p.add_argument("--only")
        else:
            p.add_argument("obj")
            p.add_argument("--src")
        p.add_argument("--n", type=int, default=1)
        p.add_argument("--seed", type=int)
        if name == "compare":
            p.add_argument("--models")
        else:
            p.add_argument("--model")
        p.set_defaults(func=func)
    args = parser.parse_args()
    sys.exit(args.func(args) or 0)


if __name__ == "__main__":
    main()
