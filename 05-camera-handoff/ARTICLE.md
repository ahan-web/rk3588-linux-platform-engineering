# Which Video Node Feeds the Detector?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![A missing link between the sensor and the ISP blocks the main output](cover.png)

*A sensor answered, yet there was still no route to a frame. Here is how I decide what evidence to ask for at the camera boundary.*

The sensor started responding before I could get a picture. Until then I had a fairly direct symptom to work with. Linux could not identify the sensor. Once identification succeeded, I could name the component that was present. I still could not say where an application should look for the pixels.

On the RK3588 setup I was working with, the video graph was missing a link. That detail changed what I wanted to see in a camera bring-up report. If I wrote down only that the sensor was detected, a perfectly reasonable reader might start looking for a problem with image processing or the application. The evidence still belonged much closer to the input.

## What a reply from the sensor bought me

There are two conversations going on when I bring up a camera. One involves asking the sensor who it is and configuring it. The other involves moving pixels through the rest of the system. A successful exchange in the first conversation gives me a reason to keep investigating the second.

The SDK already had support for the sensor, the video input and the image signal processor, or ISP. It also supplied image quality settings. My part of the work involved making those pieces agree with the board configuration and following the output far enough to display a picture. I started by comparing the power configuration with the device tree and checking how the sensor was connected.

The order of events matters here. Initially the sensor could not be identified. After work on the connection it was recognized, but the graph still lacked the links I needed. With the board powered off, the camera was connected before starting the system again. This time I could follow the links, check the image quality service and see video from the main path.

I keep the sequence in that form because several conditions can change across a restart. The observation tells me when a usable path appeared. It leaves room for a separate investigation into exactly why the earlier attempt failed. Simply assigning the cause to the last physical action would make the account sound much more certain than the evidence allows.

## The number that belonged to one configuration

A video node number is a convenient answer when someone is standing beside a working setup and wants to see a picture. I used the node I had verified for the display pipeline. On another board configuration the number for that role was different. Both observations were useful, provided I kept each one attached to the setup where it was made.

Consider what happens if that number is the only piece of information that makes it into an application example. A reader can substitute another number until the application opens a device. They still have to decide whether the image comes from the intended output. A preview can be a perfectly good picture and a poor choice for the input the application expects.

That example is a risk I want to address in a design review. I have no observation of the detector opening an incorrect node during this work. The difference in numbering alone is enough to make me uncomfortable using the number as the definition of the interface.

For a small demonstration I would still be happy with a manually checked node. I would write down what I followed to get there. Which input was connected? Which processing path was active? What role did the output have and which format did I expect the reader to receive? Those answers let someone else repeat the check when enumeration changes.

## A small graph I can take apart

For the public example I wrote a selector that runs entirely on a host. It takes a fictional graph and a description of a single frame. I chose a graph small enough to trace with a pencil. A sensor feeds an ISP, and two possible outputs sit on the other side. One has the main role and the other supplies a preview.

Both outputs initially advertise the same single-byte grayscale format. That is deliberate. A selector based only on format has no way to explain why it chose one over the other. If you reverse their order in the file, a routine that takes the first match can silently change its answer.

My selector first checks that the sensor has an enabled route to the ISP. It follows enabled output links and takes the main role into account. Only a candidate compatible with the requested format can survive. With exactly one survivor the program can return a node number. With two I would rather see a clear ambiguity error while the graph is still in front of me.

The easiest test to overlook is the one that succeeds twice. Run the original graph, then run the version with a new number for the main output. The answers differ by number and agree by role. A test that insists on the original number would fail precisely when the selector was doing its job.

Now disable the input link and leave all the output descriptions in place. The file still contains the right role and an attractive format. The selector refuses to proceed because those descriptions alone cannot establish a route. This is the part of the exercise closest to the gap I saw between sensor recognition and usable video.

## Following a tuning file into the image

There was another route worth tracing, this time through the build. A sensor tuning file could live in a source location as well as in the overlay that actually contributes files to the root filesystem. Looking at the file I had just edited would tell me very little if the image assembly step took its input from the other location.

The integration work left a single authoritative copy in the overlay used for the image and documented the move at the former location. The note has a practical purpose. Someone searching where the settings used to live can find the new source without recreating a second editable copy.

In the exercise I represent the contents with short fictional labels. The ordinary graph has one profile in the overlay. A conflicting graph also carries a different copy elsewhere. The check refuses the conflict even when the video route is unambiguous. It makes the packaging question visible without requiring actual tuning material.

A passing check means I know which label would be supplied under this little model. I would need a controlled image comparison to say anything about an improvement in quality. Even seeing the quality service running on a board leaves open what exposure or color I will get in a particular scene.

## The moment the application takes responsibility

A path through a graph gets me to a useful place to ask a more precise question. Suppose I hand the application a buffer right now. What does the application need to know to read this frame correctly and give the storage back safely?

I put my proposed answer in frame.json. The tiny synthetic grid has three visible pixels per row and a stride of four bytes. Each row ends with padding. Read the first three bytes, advance by the visible width and the next value you read is padding from the first row. The image has already shifted before any model code gets involved.

It is easy to make a test picture that hides this mistake. Fill the whole grid with the same value and set the padding to that value too. Then either interpretation of the stride gives a plausible result. The fixture varies the rows and makes the first visible byte of the second row different from the preceding padding. I can work out the intended result by inspection.

Here is a quick check I would give a new reader of the example. Count from zero and ask which byte holds the first pixel of the second row. The answer is byte four. Now make the width equal to the stride. Both ways of walking the rows work in that case, which is why I keep the padded example around.

The frame also has an identity and a timestamp with a named clock and unit. If I later compare capture and consumption times I need to know whether subtraction even makes sense. A frame identifier helps keep a delayed result associated with the right image when several frames are in flight.

The format and range fields tell the consumer how the example represents a pixel. The release field says that the last reader has to finish before the producer can reuse the buffer. In a synchronous loop it is tempting to treat the return from a function as that moment. If the function merely queues work, somebody still needs to own the outstanding read.

The Python exercise checks the declared rule and the layout. It has no live buffers and cannot catch a reader that keeps using one after release. I would want a separate test of the actual consumer, with a way to associate completed reads with the frame identifiers, before relying on that lifetime rule in a running pipeline.

## What I would hand to the next engineer

I would give the person working on object detection a verified output role and a frame description alongside the current node number. That gives us a place to divide an investigation. I can check whether the camera side delivered the agreed rows. The inference side can show how it converted those rows into model input and mapped results back into the original image.

A picture on the display answered an important question during bring-up. It told me I had reached a working video path under the conditions I checked. Frame continuity over time and detector accuracy each need their own evidence. Keeping that distinction makes the first picture more useful to me. I know exactly which question it answered, and I know what to ask for when the next board gives the same output a different number.

## Explore the example

[Source](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/05-camera-handoff/src/select_capture.py) | [Tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/05-camera-handoff/tests/test_capture.py) | [Decision record](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/05-camera-handoff/ADR.md) | [Synthetic graph](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/05-camera-handoff/fixtures/graph.json) | [Frame contract](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/05-camera-handoff/fixtures/frame.json)
