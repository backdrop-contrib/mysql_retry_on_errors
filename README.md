MySQL Retry on Errors
=====================

Under certain conditions, Backdrop can throw fatal database errors/exceptions on sites
with lots of concurrent editing or during complex batch operations. The most common example is a deadlock, where 
two people save something at the same moment and the database has to cancel one of them.

When that happens while saving, this module waits a brief (random) period and then retries the entire save. The user 
normally never notices. If the error still persists after a set number of attempts, Backdrop will fall back to its 
default behavior and throw the fatal error/exception.

**If you have never experienced this type of problem, you do not need this project.**


## Installation

Install and enable the module as normal.

To see if it is working, visit admin/reports/status and look for "MySQL Retry on Errors". It lists the types of 
entities which are covered.

If you ever want to remove this module, be sure to disable it before you delete its files.


## What Gets Retried (and What Doesn't)

Saving any of the following is retried, no matter if it was from a form or from another module's code:

* Content (nodes)
* Users
* Comments
* Files
* Taxonomy terms
* Entities from other modules, if they use Backdrop's default class for saving (EntityDatabaseStorageController)

These are the database errors which cause a retry:

* 1213 = deadlock
* 1205 = wait timeout
* 1412 = table structure being modified while trying to access

The following are **not** retried:

* **Lost connections** (2006 and 2013). Backdrop does not reconnect, and there is no way to know if the save actually 
  went through.
* **Saves which are part of a larger transaction** (started by another module's code). Starting over only part of a 
  transaction could lose data.
* **Users with a newly uploaded picture.** The file gets moved during the save, and that cannot be done twice.
* **Deleting**, and any other queries which a module runs directly.
* Entities whose saving is handled by another module's own class.


## Things to Know

**Other modules' code may run more than once.** The database undoes a failed save completely, but it cannot undo 
things which happen outside of the database. For example, if one of your modules sends an email whenever content is 
saved, a retry might send that email twice.

**A wait timeout can take a while.** Error 1205 only happens after the server has already waited for 
`innodb_lock_wait_timeout` seconds (50 by default), and every retry can wait that long again. With 3 retries, a page 
could take more than 3 minutes to fail.


## Optional Settings

The defaults should be fine for most sites. If you would like to change them, add any of the following to 
your settings.php file:

```
$settings['mysql_retry_on_errors'] = array(
  'max_retries' => 3,
  'retry_on_error_codes' => array(1213, 1205, 1412),  // any other codes are ignored
  'min_delay' => 100,  // in milliseconds
  'max_delay' => 1000,  // in milliseconds (anything over 2000 will be capped at 2000)
);
```


## Logging

In your watchdog (admin/reports/dblog) retry attempts will be logged as type "mysql_retry_on_errors".

Backdrop also logs an error of its own for every failed attempt, under the type of entity (for example, "node"). If 
there is a retry logged right after it, and no more errors after that, then the save went through.


## Upgrading from an Earlier Version

Earlier versions of this module used a custom database driver. It is no longer needed, and the first versions of it 
could lose data after a deadlock, so please stop using it:

1. Update the module's files, then run update.php.
2. In your settings.php file, remove this line: `$database['driver'] = 'mysql_retry_on_errors';`
3. Make sure your site still works. Then, delete "mysql_retry_on_errors" from your core/includes/database directory.

Be sure to do them in that order, because your site will not load if settings.php asks for a driver which is not there.

You may keep your `$settings['mysql_retry_on_errors']` array. The driver's files are still included with this module, 
but only so that existing sites keep working until they have completed these steps.

Note: the driver could also retry single queries which were not part of a save. This module no longer does that.


## Future Plans

A PR will be submitted to add this retry logic into Backdrop's core code.  If that is accepted, this project will
become obsolete.

See this issue for updates: https://github.com/backdrop/backdrop-issues/issues/7092

## Current Maintainers

* [Richard Peacock](https://github.com/swampopus)
* Seeking additional maintainers.


Credits
-------

- Created for Backdrop CMS by [Richard Peacock](https://github.com/swampopus)
- Development sponsored by [FlightPath Academics](https://flightpathacademics.com)

Assisted by AI




