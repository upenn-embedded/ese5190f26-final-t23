// Desk Music Controller - page script

var content = document.getElementById("content");
var toc = document.getElementById("toc");

// make an id from heading text if it has none
function make_id(text) {
  return text.toLowerCase().trim()
    .replace(/[^a-z0-9\s-]/g, "")
    .replace(/\s+/g, "-");
}

// 1. table of contents from h2 and h3
var headings = content.querySelectorAll("h2, h3");
var links = [];

for (var i = 0; i < headings.length; i++) {
  var h = headings[i];
  if (!h.id) {
    h.id = make_id(h.textContent);
  }

  var a = document.createElement("a");
  a.href = "#" + h.id;
  a.textContent = h.textContent.replace(/:$/, "");
  if (h.tagName == "H3") {
    a.className = "sub";
  }
  toc.appendChild(a);
  links.push(a);
}

// 2. highlight the section we are reading
function update_toc() {
  var current = 0;
  for (var i = 0; i < headings.length; i++) {
    if (headings[i].getBoundingClientRect().top < 160) {
      current = i;
    }
  }
  for (var j = 0; j < links.length; j++) {
    links[j].classList.remove("active");
  }
  if (links.length > 0) {
    links[current].classList.add("active");
  }
}

// 3. tables scroll on small screens
var tables = content.querySelectorAll("table");
for (var i = 0; i < tables.length; i++) {
  var wrap = document.createElement("div");
  wrap.className = "table-wrap";
  tables[i].parentNode.insertBefore(wrap, tables[i]);
  wrap.appendChild(tables[i]);
}

// 4. many images in one paragraph become a grid
var paragraphs = content.querySelectorAll("p");
for (var i = 0; i < paragraphs.length; i++) {
  var p = paragraphs[i];
  var imgs = p.querySelectorAll("img");
  if (imgs.length >= 2) {
    var grid = document.createElement("div");
    grid.className = "gallery";
    for (var j = 0; j < imgs.length; j++) {
      grid.appendChild(imgs[j]);
    }
    p.parentNode.insertBefore(grid, p.nextSibling);
    if (p.textContent.trim() == "") {
      p.remove();
    }
  }
}

// 5. click an image to see it bigger
var lightbox = document.getElementById("lightbox");
var big_img = lightbox.querySelector("img");
var caption = lightbox.querySelector(".lightbox-cap");

var images = document.querySelectorAll("#content img, .photo img");
for (var i = 0; i < images.length; i++) {
  images[i].addEventListener("click", function () {
    big_img.src = this.src;
    caption.textContent = this.alt;
    lightbox.classList.add("open");
  });
}

lightbox.addEventListener("click", function () {
  lightbox.classList.remove("open");
});

document.addEventListener("keydown", function (e) {
  if (e.key == "Escape") {
    lightbox.classList.remove("open");
  }
});

// 6. outside links open in a new tab
var all_links = content.querySelectorAll("a[href^='http']");
for (var i = 0; i < all_links.length; i++) {
  all_links[i].target = "_blank";
  all_links[i].rel = "noopener";
}

// 7. story panels fade in when they come on screen
var panels = document.querySelectorAll(".panel");
var watcher = new IntersectionObserver(function (list) {
  for (var i = 0; i < list.length; i++) {
    if (list[i].isIntersecting) {
      list[i].target.classList.add("visible");
    } else {
      list[i].target.classList.remove("visible");
    }
  }
}, { threshold: 0.3 });
for (var i = 0; i < panels.length; i++) {
  watcher.observe(panels[i]);
}

// 8. back to top button
var top_btn = document.getElementById("to-top");
top_btn.addEventListener("click", function () {
  window.scrollTo(0, 0);
});

window.addEventListener("scroll", function () {
  if (window.scrollY > 600) {
    top_btn.classList.add("show");
  } else {
    top_btn.classList.remove("show");
  }
  update_toc();
});

update_toc();
